/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Text/TextParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HangingPunctuation.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextAutospace.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextIndent.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextTransform.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeTextWrapShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                PropertyParserResult &result) noexcept
  {
    Maybe<Property> mode;
    Maybe<Property> style;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (!mode && (mode = PropertyParsing::ConsumeTextWrapMode(tokens)))
      {
        continue;
      }

      if (!style && (style = PropertyParsing::ConsumeTextWrapStyle(tokens)))
      {
        continue;
      }

      // If we didn't find at least one match, this is an invalid shorthand and we have to ignore it.
      return false;
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    // Fill in default values if one was missing from the multi-value syntax.
    if (!mode)
    {
      mode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, ValueId::Wrap);
    }

    if (!style)
    {
      style = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapStyle, ValueId::Auto);
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::TextWrapMode, krys::move(mode));
    result.AddPropertyForCurrentShorthand(state, PropertyId::TextWrapStyle, krys::move(style));

    return true;
  }

  bool ConsumeWhiteSpaceShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                  PropertyParserResult &result) noexcept
  {
    Maybe<Property> whiteSpaceCollapse;
    Maybe<Property> textWrapMode;

    // Single value syntax.
    auto singleValueKeyword =
      ConsumeIdentRaw<ValueId::Normal, ValueId::Pre, ValueId::PreLine, ValueId::PreWrap>(tokens);

    if (singleValueKeyword)
    {
      switch (*singleValueKeyword)
      {
        case ValueId::Normal:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, ValueId::Collapse);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, ValueId::Wrap);
          break;
        }
        case ValueId::Pre:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, ValueId::Preserve);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, ValueId::Nowrap);
          break;
        }
        case ValueId::PreLine:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, ValueId::PreserveBreaks);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, ValueId::Wrap);
          break;
        }
        case ValueId::PreWrap:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, ValueId::Preserve);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, ValueId::Wrap);
          break;
        }
        default:
        {
          krys_debug_assert(false);
          return false;
        }
      }
    }
    else
    {
      // Multi-value syntax.
      for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
      {
        if (!whiteSpaceCollapse && (whiteSpaceCollapse = PropertyParsing::ConsumeWhiteSpaceCollapse(tokens)))
        {
          continue;
        }

        if (!textWrapMode && (textWrapMode = PropertyParsing::ConsumeTextWrapMode(tokens)))
        {
          continue;
        }

        // If we didn't find at least one match, this is an invalid shorthand and we have to ignore it.
        return false;
      }
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    // Fill in default values if one was missing from the multi-value syntax.
    if (!whiteSpaceCollapse)
    {
      whiteSpaceCollapse =
        PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, ValueId::Collapse);
    }

    if (!textWrapMode)
    {
      textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, ValueId::Wrap);
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::WhiteSpaceCollapse,
                                          krys::move(whiteSpaceCollapse));
    result.AddPropertyForCurrentShorthand(state, PropertyId::TextWrapMode, krys::move(textWrapMode));

    return true;
  }

  Maybe<css::specified::TextTransform> ConsumeTextTransform(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    using css::specified::TextTransform;
    if (auto keyword = MetaConsumer<keywords::None, keywords::MathAuto>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword,
                            [](auto keyword) -> Maybe<TextTransform> { return TextTransform {keyword}; });
    }

    css::specified::TextTransformKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.Case, combination.FullWidth, combination.FullSizeKana))
    {
      return null;
    }
    return TextTransform {krys::move(combination)};
  }

  Maybe<css::specified::HangingPunctuation> ConsumeHangingPunctuation(TokenRange &tokens,
                                                                      PropertyParserState &state) noexcept
  {
    using css::specified::HangingPunctuation;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return HangingPunctuation {keywords::None {}};
    }

    css::specified::HangingPunctuationKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.First, combination.End, combination.Last))
    {
      return null;
    }
    return HangingPunctuation {krys::move(combination)};
  }

  Maybe<css::specified::TextAutospace> ConsumeTextAutospace(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    using css::specified::TextAutospace;
    if (auto keyword =
          MetaConsumer<keywords::Normal, keywords::Auto, keywords::NoAutospace>::Consume(tokens, state))
    {
      return krys::SwitchOn(*keyword,
                            [](auto keyword) -> Maybe<TextAutospace> { return TextAutospace {keyword}; });
    }

    css::specified::TextAutospaceKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.IdeographAlpha, combination.IdeographNumeric))
    {
      return null;
    }
    return TextAutospace {krys::move(combination)};
  }
}

namespace krys::web::css::parse_property
{
  Maybe<css::specified::TextIndent> ConsumeTextIndent(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::TextIndent;
    using css::specified::TextIndentLength;

    Maybe<TextIndentLength> length;
    Maybe<keywords::Hanging> hanging;
    Maybe<keywords::EachLine> eachLine;
    while (!tokens.IsAtEnd())
    {
      if (!hanging && ConsumeIdentRaw<ValueId::Hanging>(tokens))
      {
        hanging = keywords::Hanging {};
        continue;
      }
      if (!eachLine && ConsumeIdentRaw<ValueId::EachLine>(tokens))
      {
        eachLine = keywords::EachLine {};
        continue;
      }
      if (!length)
      {
        length = MetaConsumer<TextIndentLength>::Consume(tokens, state);
        if (length)
        {
          continue;
        }
      }
      break;
    }

    if (!length)
    {
      return null;
    }
    if (!hanging && !eachLine)
    {
      return TextIndent {krys::move(*length)};
    }
    return TextIndent {SpaceSeparatedTuple {krys::move(*length), hanging, eachLine}};
  }

  Maybe<css::specified::HyphenateLimitChars> ConsumeHyphenateLimitChars(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
  {
    using css::specified::HyphenateLimitChars;
    using Edge = css::specified::HyphenateLimitEdge;

    auto consumeEdge = [&]() -> Maybe<Edge>
    {
      return MetaConsumer<keywords::Auto, css::specified::Integer<NonNegative, short>>::Consume(
        tokens, state, {}, {}, [](auto value) { return Edge {krys::move(value)}; });
    };

    auto word = consumeEdge();
    if (!word)
    {
      return null;
    }
    auto before = consumeEdge();
    if (!before)
    {
      return HyphenateLimitChars {krys::move(*word)};
    }
    auto after = consumeEdge();
    if (!after)
    {
      return HyphenateLimitChars {SpaceSeparatedTuple {krys::move(*word), krys::move(*before)}};
    }
    return HyphenateLimitChars {
      SpaceSeparatedTuple {krys::move(*word), krys::move(*before), krys::move(*after)}};
  }
}
