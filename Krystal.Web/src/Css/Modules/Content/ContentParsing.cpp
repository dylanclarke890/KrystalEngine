/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Content/ContentParsing.hpp"
#include "Krystal.Web/Css/Modules/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/Modules/Content/Specified/Quotes.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Modules/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Attr.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeQuotes(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'quotes'> = auto | none | match-parent | [ <string> <string> ]+
    // https://drafts.csswg.org/css-content-3/#propdef-quotes

    // FIXME: Support `match-parent`.
    using css::specified::Quotes;
    if (auto keyword = MetaConsumer<keywords::Auto, keywords::None>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto keyword) -> RefPtr<Value>
                            { return TypedValue<Quotes>::Create(Quotes {keyword}); });
    }

    auto consumeString = [&]() -> Maybe<CSSOMString>
    {
      if (tokens.Peek().Type() != TokenType::String)
      {
        return null;
      }
      return CSSOMString {ConsumeStringRaw(tokens)};
    };

    SpaceSeparatedList<css::specified::QuotePair> pairs;
    while (!tokens.IsAtEnd())
    {
      auto open = consumeString();
      auto close = consumeString();
      if (!open || !close)
      {
        return nullptr;
      }
      pairs.Value.push_back({.Open = krys::move(*open), .Close = krys::move(*close)});
    }
    if (pairs.Value.empty())
    {
      return nullptr;
    }
    return TypedValue<Quotes>::Create(Quotes {krys::move(pairs)});
  }

  namespace
  {
    /// @brief Consumes the style after a `counter()` or `counters()`'s other arguments, if any.
    /// @return Whether @p args is valid.
    KRYS_NODISCARD bool ConsumeOptionalCounterStyle(TokenRange &args, Maybe<CustomIdentifier> &style) noexcept
    {
      if (ConsumeComma(args))
      {
        style = ConsumeCounterStyle(args);
        if (!style)
        {
          return false;
        }
        if (style->Value == ToString(ValueId::Decimal))
        {
          style = null;
        }
      }
      return args.IsAtEnd();
    }

    KRYS_NODISCARD Maybe<css::specified::CounterFunction> ConsumeCounterFunction(TokenRange args) noexcept
    {
      // counter() = counter( <counter-name>, <counter-style>? )
      // https://drafts.csswg.org/css-lists-3/#funcdef-counter
      auto name = ConsumeCustomIdentRaw(args);
      Maybe<CustomIdentifier> style;
      if (!name || !ConsumeOptionalCounterStyle(args, style))
      {
        return null;
      }
      return css::specified::CounterFunction {
        .Parameters = {CustomIdentifier {CSSOMStringAtom {*name}}, krys::move(style)}};
    }

    KRYS_NODISCARD Maybe<css::specified::CountersFunction> ConsumeCountersFunction(TokenRange args) noexcept
    {
      // counters() = counters( <counter-name>, <string>, <counter-style>? )
      // https://drafts.csswg.org/css-lists-3/#funcdef-counters
      auto name = ConsumeCustomIdentRaw(args);
      if (!name || !ConsumeComma(args) || args.Peek().Type() != TokenType::String)
      {
        return null;
      }
      CSSOMStringAtom separator {ConsumeStringRaw(args)};
      Maybe<CustomIdentifier> style;
      if (!ConsumeOptionalCounterStyle(args, style))
      {
        return null;
      }
      return css::specified::CountersFunction {
        .Parameters = {CustomIdentifier {CSSOMStringAtom {*name}}, krys::move(separator), krys::move(style)}};
    }

    /// @brief A string or `attr()`, which both the content and its alternative text may have.
    template <typename Item>
    KRYS_NODISCARD Maybe<Item> ConsumeTextItem(TokenRange &tokens, PropertyParserState &state) noexcept
    {
      if (tokens.Peek().Type() == TokenType::String)
      {
        return Item {CSSOMString {ConsumeStringRaw(tokens)}};
      }
      if (tokens.Peek().FunctionId() == ValueId::Attr)
      {
        if (auto attr = ConsumeAttr(ConsumeFunction(tokens), state))
        {
          return Item {krys::move(*attr)};
        }
      }
      return null;
    }

    KRYS_NODISCARD Maybe<css::specified::ContentItem> ConsumeContentItem(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept
    {
      using css::specified::ContentItem;
      if (tokens.Peek().Type() == TokenType::String || tokens.Peek().FunctionId() == ValueId::Attr)
      {
        return ConsumeTextItem<ContentItem>(tokens, state);
      }
      if (auto quote = MetaConsumer<keywords::OpenQuote, keywords::CloseQuote, keywords::NoOpenQuote,
                                    keywords::NoCloseQuote>::Consume(tokens, state))
      {
        return krys::SwitchOn(*quote, [](auto keyword) { return ContentItem {keyword}; });
      }
      if (tokens.Peek().FunctionId() == ValueId::Counter)
      {
        auto counter = ConsumeCounterFunction(ConsumeFunction(tokens));
        return counter ? Maybe<ContentItem> {krys::move(*counter)} : null;
      }
      if (tokens.Peek().FunctionId() == ValueId::Counters)
      {
        auto counters = ConsumeCountersFunction(ConsumeFunction(tokens));
        return counters ? Maybe<ContentItem> {krys::move(*counters)} : null;
      }
      auto image = ConsumeImageRaw(tokens, state);
      return image ? Maybe<ContentItem> {krys::move(*image)} : null;
    }
  }

  RefPtr<Value> ConsumeContent(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::Content;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<Content>::Create({keywords::Normal {}});
    }
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<Content>::Create({keywords::None {}});
    }

    css::specified::ContentList content;
    do
    {
      auto item = ConsumeContentItem(tokens, state);
      if (!item)
      {
        return nullptr;
      }
      content.Items.Value.push_back(krys::move(*item));
    } while (!tokens.IsAtEnd()
             && !(tokens.Peek().Type() == TokenType::Delim && tokens.Peek().Delimiter() == U'/'));

    if (ConsumeSlash(tokens))
    {
      auto &altText = content.AltText.emplace();
      do
      {
        auto item = ConsumeTextItem<css::specified::ContentAltTextItem>(tokens, state);
        if (!item)
        {
          return nullptr;
        }
        altText.Value.push_back(krys::move(*item));
      } while (!tokens.IsAtEnd());
    }

    return TypedValue<Content>::Create({krys::move(content)});
  }
}
