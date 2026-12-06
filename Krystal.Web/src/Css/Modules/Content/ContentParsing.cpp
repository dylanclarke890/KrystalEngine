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
#include "Krystal.Web/Css/Modules/Content/Specified/ContentWithAltText.hpp"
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
#include "Krystal.Web/Css/Values/CounterValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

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

  KRYS_NODISCARD static RefPtr<Value> ConsumeCounterContent(TokenRange args,
                                                            PropertyParserState &state) noexcept
  {
    // counter()  =  counter( <counter-name>, <counter-style>? )
    // https://www.w3.org/TR/css-lists-3/#funcdef-counter

    auto maybeIdent = ConsumeCustomIdentRaw(args);
    if (maybeIdent == null)
    {
      return nullptr;
    }

    CSSOMStringAtom identifier {*maybeIdent};

    RefPtr<Value> counterStyle;
    if (ConsumeComma(args))
    {
      counterStyle = ConsumeCounterStyle(args, state);
      if (!counterStyle)
      {
        return nullptr;
      }
    }

    if (!counterStyle)
    {
      counterStyle = PrimitiveValue::Create(ValueId::Decimal);
    }

    if (!args.IsAtEnd())
    {
      return nullptr;
    }

    return CounterValue::Create(krys::move(identifier), null, krys::move(counterStyle));
  }

  KRYS_NODISCARD static RefPtr<Value> ConsumeCountersContent(TokenRange args,
                                                             PropertyParserState &state) noexcept
  {
    // counters() = counters( <counter-name>, <string>, <counter-style>? )
    // https://www.w3.org/TR/css-lists-3/#funcdef-counters

    auto maybeIdent = ConsumeCustomIdentRaw(args);
    if (maybeIdent == null)
    {
      return nullptr;
    }

    CSSOMStringAtom identifier {*maybeIdent};
    if (!ConsumeComma(args) || args.Peek().Type() != TokenType::String)
    {
      return nullptr;
    }
    CSSOMStringAtom separator {args.Consume().IdentCodePoints()};
    args.DiscardWhitespace();

    RefPtr<Value> counterStyle;
    if (ConsumeComma(args))
    {
      counterStyle = ConsumeCounterStyle(args, state);
      if (!counterStyle)
      {
        return nullptr;
      }
    }

    if (!counterStyle)
    {
      counterStyle = PrimitiveValue::Create(ValueId::Decimal);
    }

    if (!args.IsAtEnd())
    {
      return nullptr;
    }

    return CounterValue::Create(krys::move(identifier), krys::move(separator), krys::move(counterStyle));
  }

  RefPtr<Value> ConsumeContent(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // Standard says this should be:
    //
    // <'content'> = normal | none | [ <content-replacement> | <content-list> ] [/ [ <string> | <counter> |
    // <attr()> ]+ ]? https://drafts.csswg.org/css-content-3/#propdef-content

    if (IdentMatches<ValueId::None, ValueId::Normal>(tokens.Peek().ValueId()))
    {
      return ConsumeIdent(tokens);
    }

    enum class ContentListType : bool
    {
      VisibleContent,
      AltText,
    };

    auto ConsumeContentList = [&](ValueListBuilder &values, ContentListType type) -> bool
    {
      bool shouldEnd = false;
      do
      {
        RefPtr<Value> parsedValue = ConsumeString(tokens);
        if (type == ContentListType::VisibleContent)
        {
          if (!parsedValue)
          {
            parsedValue = ConsumeImage(tokens, state);
          }

          if (!parsedValue)
          {
            parsedValue = ConsumeIdent<ValueId::OpenQuote, ValueId::CloseQuote, ValueId::NoOpenQuote,
                                       ValueId::NoCloseQuote>(tokens);
          }
        }
        if (!parsedValue)
        {
          if (tokens.Peek().FunctionId() == ValueId::Attr)
          {
            parsedValue = ConsumeAttr(ConsumeFunction(tokens), state);
          }
          // FIXME: Alt-text should support counters.
          else if (type == ContentListType::VisibleContent)
          {
            if (tokens.Peek().FunctionId() == ValueId::Counter)
            {
              parsedValue = ConsumeCounterContent(ConsumeFunction(tokens), state);
            }
            else if (tokens.Peek().FunctionId() == ValueId::Counters)
            {
              parsedValue = ConsumeCountersContent(ConsumeFunction(tokens), state);
            }
          }

          if (!parsedValue)
          {
            return false;
          }
        }
        values.push_back(krys::move(parsedValue));

        // Visible content parsing ends at '/' or end of tokens.
        if (type == ContentListType::VisibleContent && !tokens.IsAtEnd())
        {
          auto &value = tokens.Peek();
          if (value.Type() == TokenType::Delim && value.Delimiter() == U'/')
          {
            shouldEnd = true;
          }
        }

        shouldEnd = shouldEnd || tokens.IsAtEnd();
      } while (!shouldEnd);
      return true;
    };

    ValueListBuilder visibleContent;
    if (!ConsumeContentList(visibleContent, ContentListType::VisibleContent))
    {
      return nullptr;
    }

    // Consume alt-text content if there is any.
    if (ConsumeSlash(tokens))
    {
      ValueListBuilder altText;
      if (!ConsumeContentList(altText, ContentListType::AltText))
      {
        return nullptr;
      }

      return TypedValue<css::specified::ContentWithAltText>::Create(css::specified::ContentWithAltText {
        .Content = ValueList::CreateSpaceSeparated(krys::move(visibleContent)),
        .AltText = ValueList::CreateSpaceSeparated(krys::move(altText)),
      });
    }

    return ValueList::CreateSpaceSeparated(krys::move(visibleContent));
  }
}
