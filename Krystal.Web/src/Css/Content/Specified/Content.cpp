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

#include "Krystal.Web/Css/Content/Specified/Content.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterName.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  /// @brief Consumes the style after a `counter()` or `counters()`'s other arguments, if any.
  /// @return Whether @p args is valid.
  KRYS_NODISCARD static bool ConsumeOptionalCounterStyle(TokenRange &args, PropertyParserState &state,
                                                         Maybe<CustomIdentifier> &style) noexcept
  {
    if (ConsumeComma(args))
    {
      style = ConsumeCounterStyle(args, state);
      if (!style)
      {
        return false;
      }
      if (style->Value == ToString(KeywordId::Decimal))
      {
        style = null;
      }
    }
    return args.IsAtEnd();
  }

  KRYS_NODISCARD static Maybe<specified::CounterFunction>
    ConsumeCounterFunction(TokenRange args, PropertyParserState &state) noexcept
  {
    // counter() = counter( <counter-name>, <counter-style>? )
    // https://drafts.csswg.org/css-lists-3/#funcdef-counter
    auto name = Parse<specified::CounterName>(args, state);
    Maybe<CustomIdentifier> style;
    if (!name || !ConsumeOptionalCounterStyle(args, state, style))
    {
      return null;
    }
    return specified::CounterFunction {.Parameters = {krys::move(*name), krys::move(style)}};
  }

  KRYS_NODISCARD static Maybe<specified::CountersFunction>
    ConsumeCountersFunction(TokenRange args, PropertyParserState &state) noexcept
  {
    // counters() = counters( <counter-name>, <string>, <counter-style>? )
    // https://drafts.csswg.org/css-lists-3/#funcdef-counters
    auto name = Parse<specified::CounterName>(args, state);
    if (!name || !ConsumeComma(args))
    {
      return null;
    }
    auto separator = Parse<CSSOMStringAtom>(args, state);
    if (!separator)
    {
      return null;
    }
    Maybe<CustomIdentifier> style;
    if (!ConsumeOptionalCounterStyle(args, state, style))
    {
      return null;
    }
    return specified::CountersFunction {
      .Parameters = {krys::move(*name), krys::move(*separator), krys::move(style)}};
  }

  KRYS_NODISCARD static Maybe<specified::ContentItem> ConsumeContentItem(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept
  {
    using specified::ContentItem;
    if (auto text = Parse<CSSOMString>(tokens, state))
    {
      return krys::move(*text);
    }
    if (auto attr = Parse<specified::AttrFunction>(tokens, state))
    {
      return krys::move(*attr);
    }
    if (auto quote =
          Parse<keywords::OpenQuote, keywords::CloseQuote, keywords::NoOpenQuote, keywords::NoCloseQuote>(
            tokens, state))
    {
      return krys::SwitchOn(*quote, [](auto keyword) { return ContentItem {keyword}; });
    }
    if (tokens.Peek().FunctionId() == KeywordId::Counter)
    {
      auto counter = ConsumeCounterFunction(ConsumeFunction(tokens), state);
      return counter ? Maybe<ContentItem> {krys::move(*counter)} : null;
    }
    if (tokens.Peek().FunctionId() == KeywordId::Counters)
    {
      auto counters = ConsumeCountersFunction(ConsumeFunction(tokens), state);
      return counters ? Maybe<ContentItem> {krys::move(*counters)} : null;
    }
    auto image = ConsumeImage(tokens, state);
    return image ? Maybe<ContentItem> {krys::move(*image)} : null;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Content> Parse<specified::Content>::operator()(TokenRange &tokens,
                                                                  PropertyParserState &state,
                                                                  const NumberParsingOptions &) noexcept
  {
    using specified::Content;
    if (parse_property::ConsumeIdent<KeywordId::Normal>(tokens))
    {
      return Content {keywords::Normal {}};
    }
    if (parse_property::ConsumeIdent<KeywordId::None>(tokens))
    {
      return Content {keywords::None {}};
    }

    auto copy = tokens;
    specified::ContentList content;
    do
    {
      auto item = parse_property::ConsumeContentItem(copy, state);
      if (!item)
      {
        return null;
      }
      content.Items->push_back(krys::move(*item));
    } while (!copy.IsAtEnd() && !(copy.Peek().Type() == TokenType::Delim && copy.Peek().Delimiter() == U'/'));

    if (parse_property::ConsumeSlash(copy))
    {
      auto &altText = content.AltText.emplace();
      do
      {
        auto item = css::Parse<specified::ContentAltTextItem>(copy, state);
        if (!item)
        {
          return null;
        }
        altText->push_back(krys::move(*item));
      } while (!copy.IsAtEnd());
    }

    tokens = copy;
    return Content {krys::move(content)};
  }
}
