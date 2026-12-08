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

#include "Krystal.Web/Css/Animations/AnimationsParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationComposition.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationDirection.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationDuration.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationFillMode.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationIterationCount.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationName.hpp"
#include "Krystal.Web/Css/Animations/Specified/SingleAnimationPlayState.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/ScrollAnimations/ScrollAnimationsParsing.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"

namespace krys::web::css::parse_property
{
  SmallList<Pair<ValueId, double>> ConsumeKeyframeKeyList(TokenRange &tokens,
                                                          PropertyParserState &state) noexcept
  {
    // <keyframe-selector> = from | to | <percentage [0,100]> | <timeline-range-name> <percentage>
    // https://drafts.csswg.org/css-animations-1/#typedef-keyframe-selector

    enum class RestrictedToZeroToHundredRange : bool
    {
      No,
      Yes,
    };

    auto ConsumeAndConvertPercentage = [&](TokenRange &tokens,
                                           RestrictedToZeroToHundredRange restricted) -> Maybe<double>
    {
      // FIXME: The percentage resolves without an element, so a calc() with font-relative or viewport units
      // resolves against initial values. Keep the CSS value on the BlendingKeyframe and resolve it once the
      // keyframes have a target element.
      if (auto percentage = Parse<css::specified::Percentage<>>(tokens, state))
      {
        auto resolvedPercentage =
          ToComputed(*percentage, css::ToLengthConversionData::WithoutElement()).Value;
        if (restricted == RestrictedToZeroToHundredRange::No)
        {
          return resolvedPercentage / 100;
        }

        if (resolvedPercentage >= 0 && resolvedPercentage <= 100)
        {
          return resolvedPercentage / 100;
        }
      }
      return {};
    };

    auto TimelineRange = [&](TokenRange &tokens, ValueId id) -> Maybe<Pair<ValueId, double>>
    {
      if (IsAnimationRangeKeyword(id))
      {
        // "normal" will be considered valid by isAnimationRangeKeyword() but is not valid for a @keyframes
        // rule.
        if (id == ValueId::Normal)
        {
          return {};
        }

        if (auto convertedPercentage =
              ConsumeAndConvertPercentage(tokens, RestrictedToZeroToHundredRange::No))
        {
          return {{id, *convertedPercentage}};
        }
      }

      return {};
    };

    SmallList<Pair<ValueId, double>> result;
    while (true)
    {
      tokens.DiscardWhitespace();

      if (auto identifier = ConsumeIdent(tokens))
      {
        auto valueId = *identifier;
        if (valueId == ValueId::From)
        {
          result.push_back({ValueId::Normal, 0});
        }
        else if (valueId == ValueId::To)
        {
          result.push_back({ValueId::Normal, 1});
        }
        else if (auto pair = TimelineRange(tokens, valueId))
        {
          result.push_back(*pair);
        }
        else
        {
          return {}; // Parser error, invalid value in keyframe selector
        }
      }
      else if (auto convertedPercentage =
                 ConsumeAndConvertPercentage(tokens, RestrictedToZeroToHundredRange::Yes))
      {
        result.push_back({ValueId::Normal, *convertedPercentage});
      }
      else
      {
        return {}; // Parser error, invalid value in keyframe selector
      }

      if (tokens.IsAtEnd())
      {
        return result;
      }

      if (tokens.Consume().Type() != TokenType::Comma)
      {
        return {}; // Parser error
      }
    }
  }

  SmallList<Pair<ValueId, double>> ParseKeyframeKeyList(const CSSOMString &string,
                                                        const ParserContext &context) noexcept
  {
    auto inputStream = InputStream(string);
    auto tokenizer = Tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto tokens = tokenizer.Tokens();

    // Handle leading whitespace.
    tokens.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto result = ConsumeKeyframeKeyList(tokens, state);

    // Handle trailing whitespace.
    tokens.DiscardWhitespace();

    if (!tokens.IsAtEnd())
    {
      return {};
    }

    return result;
  }

  Maybe<css::specified::SingleAnimationName> ConsumeSingleAnimationName(TokenRange &tokens,
                                                                        PropertyParserState &) noexcept
  {
    using css::specified::SingleAnimationName;
    if (ConsumeIdent<ValueId::None>(tokens))
    {
      return SingleAnimationName {keywords::None {}};
    }

    if (tokens.Peek().Type() == TokenType::String)
    {
      auto &token = tokens.ConsumeIncludingWhitespace();

      // A string that is a valid <custom-ident> other than `none` becomes one.
      CSSOMStringAtom name {token.IdentCodePoints()};
      auto valueId = ValueIdFromName(token.IdentCodePoints());
      if (IsValidCustomIdentifier(valueId) && valueId != ValueId::None)
      {
        return SingleAnimationName {CustomIdentifier {krys::move(name)}};
      }
      return SingleAnimationName {krys::move(name)};
    }

    if (auto name = ConsumeCustomIdent(tokens))
    {
      return SingleAnimationName {CustomIdentifier {CSSOMStringAtom {*name}}};
    }
    return null;
  }

  bool ConsumeAnimationShorthand(TokenRange &tokens, PropertyParserState &state,
                                 const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    auto ConsumeAnimationValueForShorthand = [&](PropertyId property) -> Maybe<Property>
    {
      switch (property)
      {
        case PropertyId::AnimationDelay:
        {
          return CreateItemProperty(property, Parse<css::specified::Time<>>(tokens, state));
        }
        case PropertyId::AnimationDirection:
        {
          return CreateItemProperty(property, Parse<css::specified::SingleAnimationDirection>(tokens, state));
        }
        case PropertyId::AnimationDuration:
        {
          return CreateItemProperty(property, Parse<css::specified::SingleAnimationDuration>(tokens, state));
        }
        case PropertyId::AnimationFillMode:
        {
          return CreateItemProperty(property, Parse<css::specified::SingleAnimationFillMode>(tokens, state));
        }
        case PropertyId::AnimationIterationCount:
        {
          return CreateItemProperty(property,
                                    Parse<css::specified::SingleAnimationIterationCount>(tokens, state));
        }
        case PropertyId::AnimationName:
        {
          return CreateItemProperty(property, ConsumeSingleAnimationName(tokens, state));
        }
        case PropertyId::AnimationPlayState:
        {
          return CreateItemProperty(property, Parse<css::specified::SingleAnimationPlayState>(tokens, state));
        }
        case PropertyId::AnimationComposition:
        {
          return CreateItemProperty(property,
                                    Parse<css::specified::SingleAnimationComposition>(tokens, state));
        }
        case PropertyId::AnimationTimeline:
        case PropertyId::AnimationRangeStart:
        case PropertyId::AnimationRangeEnd:
        {
          return null; // reset-only longhands
        }
        case PropertyId::AnimationTimingFunction:
        {
          return CreateItemProperty(property, ConsumeEasingFunction(tokens, state));
        }
        case PropertyId::TransitionBehavior:
        {
          return CreateItemProperty(property, Parse<css::specified::TransitionBehavior>(tokens, state));
        }
        default:
        {
          krys_debug_assert(false);
          return null;
        }
      }
    };

    const size_t longhandCount = shorthand.Size();
    const size_t maxLonghandCount = 11uz;
    krys_debug_assert(longhandCount <= maxLonghandCount);

    auto shorthandProperties = shorthand.Properties();
    Array<Maybe<Property>, maxLonghandCount> longhands;

    auto IsResetOnlyLonghand = [](PropertyId longhand)
    {
      switch (longhand)
      {
        case PropertyId::AnimationTimeline:
        case PropertyId::AnimationRangeStart:
        case PropertyId::AnimationRangeEnd:
        {
          return true;
        }
        default:
        {
          return false;
        }
      }
    };

    do
    {
      Array<bool, maxLonghandCount> parsedLonghand = {};
      do
      {
        bool foundProperty = false;
        for (size_t i = 0uz; i < longhandCount; ++i)
        {
          if (parsedLonghand[i])
          {
            continue;
          }

          if (auto value = ConsumeAnimationValueForShorthand(shorthandProperties[i]))
          {
            parsedLonghand[i] = true;
            foundProperty = true;
            AppendItems(longhands[i], krys::move(*value));
            break;
          }
        }

        if (!foundProperty)
        {
          return false;
        }
      } while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Comma);

      for (size_t i = 0uz; i < longhandCount; ++i)
      {
        if (!parsedLonghand[i] && !IsResetOnlyLonghand(shorthandProperties[i]))
        {
          AppendItems(longhands[i], CreateInitialItemProperty(shorthandProperties[i]));
        }

        parsedLonghand[i] = false;
      }
    } while (ConsumeComma(tokens));

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      // A reset-only longhand has no items, and gets its initial value.
      result.Add(shorthandProperties[i], krys::move(longhands[i]));
    }

    return true;
  }
}
