/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/TextDecoration/TextDecorationParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisPosition.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextUnderlinePosition.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::TextShadow>
    ConsumeSingleUnresolvedTextShadow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <single-text-shadow> = [ <color>? && <length>{2,3} ]
    // https://drafts.csswg.org/css-text-decor-3/#propdef-text-shadow

    // FIXME: CSS Text Decoration 4 has updated text-shadow to use the complete box-shadow grammar:
    // <shadow> = <color>? && [<length>{2} <length [0,∞]>? <length>?] && inset?
    // https://drafts.csswg.org/css-text-decor-4/#propdef-text-shadow

    auto rangeCopy = tokens;

    Maybe<css::specified::Color> color;
    Maybe<css::specified::Length<AllUnzoomed>> x;
    Maybe<css::specified::Length<AllUnzoomed>> y;
    Maybe<css::specified::Length<NonNegativeUnzoomed>> blur;

    auto consumeOptionalColor = [&] -> bool
    {
      if (color)
      {
        return false;
      }

      auto maybeColor = ConsumeUnresolvedColor(rangeCopy, state);
      if (!maybeColor)
      {
        return false;
      }

      color = css::specified::Color(krys::move(*maybeColor));
      return !!color;
    };

    auto consumeLengths = [&] -> bool
    {
      if (x)
      {
        return false;
      }

      x = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(rangeCopy, state);
      if (!x)
      {
        return false;
      }

      y = MetaConsumer<css::specified::Length<AllUnzoomed>>::Consume(rangeCopy, state);
      if (!y)
      {
        return false;
      }

      blur = MetaConsumer<css::specified::Length<NonNegativeUnzoomed>>::Consume(rangeCopy, state);

      return true;
    };

    while (!rangeCopy.IsAtEnd())
    {
      if (consumeOptionalColor() || consumeLengths())
      {
        continue;
      }

      break;
    }

    if (!y)
    {
      return {};
    }

    tokens = rangeCopy;

    return css::specified::TextShadow {
      .Color = krys::move(color), .Location = {krys::move(*x), krys::move(*y)}, .Blur = krys::move(blur)};
  }

  KRYS_NODISCARD static Maybe<css::specified::TextShadowProperty::List>
    ConsumeUnresolvedTextShadowList(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto rangeCopy = tokens;

    css::specified::TextShadowProperty::List list;

    do
    {
      auto shadow = ConsumeSingleUnresolvedTextShadow(rangeCopy, state);
      if (!shadow)
      {
        return {};
      }

      list.Value.push_back(krys::move(*shadow));
    } while (ConsumeComma(rangeCopy));

    tokens = rangeCopy;

    return list;
  }

  KRYS_NODISCARD static Maybe<css::specified::TextShadowProperty>
    ConsumeUnresolvedTextShadow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::None)
    {
      tokens.Discard();
      tokens.DiscardWhitespace();

      return css::specified::TextShadowProperty {keywords::None {}};
    }

    if (auto textShadowList = ConsumeUnresolvedTextShadowList(tokens, state))
    {
      return css::specified::TextShadowProperty {krys::move(*textShadowList)};
    }

    return {};
  }

  RefPtr<Value> ConsumeTextShadow(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'text-shadow'> = none | [ <color>? && <length>{2,3} ]#
    // https://drafts.csswg.org/css-text-decor-3/#propdef-text-shadow

    if (auto property = ConsumeUnresolvedTextShadow(tokens, state))
    {
      return TypedValue<css::specified::TextShadowProperty>::Create(krys::move(*property));
    }

    return nullptr;
  }

  bool ConsumeTextDecorationSkipShorthand(TokenRange &tokens, PropertyParserState &state,
                                          const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    if (auto skip = ConsumeIdentRaw<ValueId::None, ValueId::Auto, ValueId::Ink>(tokens))
    {
      switch (*skip)
      {
        case ValueId::None:
        {
          result.AddPropertyForCurrentShorthand(
            state, PropertyId::TextDecorationSkipInk,
            PropertyParsing::CreateKeywordValue(PropertyId::TextDecorationSkipInk, ValueId::None));
          return tokens.IsAtEnd();
        }
        case ValueId::Auto:
        case ValueId::Ink:
        {
          result.AddPropertyForCurrentShorthand(
            state, PropertyId::TextDecorationSkipInk,
            PropertyParsing::CreateKeywordValue(PropertyId::TextDecorationSkipInk, ValueId::Auto));
          return tokens.IsAtEnd();
        }
        default:
        {
          krys_debug_assert(false);
          return false;
        }
      }
    }

    return false;
  }

  RefPtr<Value> ConsumeTextDecorationLine(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::TextDecorationLine;
    if (auto keyword = MetaConsumer<keywords::None, keywords::SpellingError, keywords::GrammarError>::Consume(
          tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto keyword) -> RefPtr<Value>
                            { return TypedValue<TextDecorationLine>::Create(TextDecorationLine {keyword}); });
    }

    css::specified::TextDecorationLineKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.Underline, combination.Overline, combination.LineThrough,
                         combination.Blink))
    {
      return nullptr;
    }
    return TypedValue<TextDecorationLine>::Create(TextDecorationLine {krys::move(combination)});
  }

  RefPtr<Value> ConsumeTextEmphasisPosition(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    Maybe<Variant<keywords::Over, keywords::Under>> vertical;
    Maybe<Variant<keywords::Right, keywords::Left>> horizontal;
    if (!ConsumeAnyOrder(tokens, state, vertical, horizontal) || !vertical)
    {
      return nullptr;
    }
    return TypedValue<css::specified::TextEmphasisPosition>::Create(css::specified::TextEmphasisPosition {
      .Vertical = krys::move(*vertical), .Horizontal = krys::move(horizontal)});
  }

  RefPtr<Value> ConsumeTextUnderlinePosition(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::TextUnderlinePosition;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<TextUnderlinePosition>::Create(TextUnderlinePosition {keywords::Auto {}});
    }

    css::specified::TextUnderlinePositionKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.Vertical, combination.Side))
    {
      return nullptr;
    }
    return TypedValue<TextUnderlinePosition>::Create(TextUnderlinePosition {krys::move(combination)});
  }
}

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeTextEmphasisStyle(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::TextEmphasisStyle;
    if (tokens.Peek().Type() == TokenType::String)
    {
      return TypedValue<TextEmphasisStyle>::Create(CSSOMStringAtom {ConsumeStringRaw(tokens)});
    }
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<TextEmphasisStyle>::Create(keywords::None {});
    }

    Maybe<css::specified::TextEmphasisFill> fill;
    Maybe<css::specified::TextEmphasisMark> mark;
    if (!ConsumeAnyOrder(tokens, state, fill, mark))
    {
      return nullptr;
    }
    if (fill && mark)
    {
      return TypedValue<TextEmphasisStyle>::Create(SpaceSeparatedTuple {*fill, *mark});
    }
    return TypedValue<TextEmphasisStyle>::Create(fill ? TextEmphasisStyle {*fill}
                                                      : TextEmphasisStyle {*mark});
  }
}
