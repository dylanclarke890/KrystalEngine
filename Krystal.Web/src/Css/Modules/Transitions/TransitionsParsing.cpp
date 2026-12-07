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

#include "Krystal.Web/Css/Modules/Transitions/TransitionsParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Modules/Easing/Specified/EasingFunction.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include <algorithm>

namespace krys::web::css::parse_property
{
  namespace
  {
    KRYS_NODISCARD Maybe<css::specified::SingleTransitionProperty>
      ConsumeSingleTransitionPropertyIdent(TokenRange &tokens, const Token &token) noexcept
    {
      using css::specified::SingleTransitionProperty;
      if (ConsumeIdentRaw<ValueId::All>(tokens))
      {
        return SingleTransitionProperty {keywords::All {}};
      }

      if (auto property = token.PropertyId(); property != PropertyId::Invalid)
      {
        tokens.Discard();
        tokens.DiscardWhitespace();

        return SingleTransitionProperty {PropertyIdentifier {property}};
      }

      if (auto name = ConsumeCustomIdentRaw(tokens))
      {
        return SingleTransitionProperty {CustomIdentifier {CSSOMStringAtom {*name}}};
      }
      return null;
    }
  }

  Maybe<css::specified::SingleTransitionProperty>
    ConsumeSingleTransitionPropertyOrNone(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // This variant of ConsumeSingleTransitionProperty is used for the slightly different
    // parse rules used for the 'transition' shorthand which allows 'none':
    //
    // <single-transition-or-none> = [ none | <single-transition-property> ]
    // https://drafts.csswg.org/css-transitions/#single-transition-property

    auto &token = tokens.Peek();
    if (token.Type() != TokenType::Ident)
    {
      return null;
    }

    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return css::specified::SingleTransitionProperty {keywords::None {}};
    }

    return ConsumeSingleTransitionPropertyIdent(tokens, token);
  }

  Maybe<css::specified::SingleTransitionProperty>
    ConsumeSingleTransitionProperty(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // "The <custom-ident> production in <single-transition-property> also excludes the keyword
    // none, in addition to the keywords always excluded from <custom-ident>."
    //
    // <single-transition-property> = all | <custom-ident>;
    // https://drafts.csswg.org/css-transitions/#single-transition-property

    auto &token = tokens.Peek();
    if (token.Type() != TokenType::Ident)
    {
      return null;
    }

    if (token.ValueId() == ValueId::None)
    {
      return null;
    }

    return ConsumeSingleTransitionPropertyIdent(tokens, token);
  }

  Maybe<CommaSeparatedList<css::specified::SingleTransitionProperty>>
    ConsumeTransitionProperty(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'transition-property'> = none | <single-transition-property>#
    // https://drafts.csswg.org/css-transitions-1/#propdef-transition-property
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return CommaSeparatedList<css::specified::SingleTransitionProperty> {
        {css::specified::SingleTransitionProperty {keywords::None {}}}};
    }
    return ConsumeCommaSeparatedList(
      tokens, [](TokenRange &tokens, PropertyParserState &state)
      { return ConsumeSingleTransitionProperty(tokens, state); }, state);
  }

  bool ConsumeTransitionShorthand(TokenRange &tokens, PropertyParserState &state,
                                  const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    // If there is more than one <single-transition> in the shorthand, and any of the transitions
    // has none as the <single-transition-property>, then the declaration is invalid.
    auto IsValidTransitionPropertyList = [](const Property &properties)
    {
      return properties.Id() != PropertyId::TransitionProperty || properties.ItemCount() < 2uz
             || std::ranges::none_of(
               properties.Items(), [](const Property &item) { return item.ValueId() == ValueId::None; });
    };

    auto ConsumeTransitionValueForShorthand = [&](PropertyId property) -> Maybe<Property>
    {
      switch (property)
      {
        case PropertyId::TransitionDelay:
        {
          return CreateItemProperty(property, ConsumeSpecified<css::specified::Time<>>(tokens, state));
        }
        case PropertyId::TransitionDuration:
        {
          return CreateItemProperty(property,
                                    ConsumeSpecified<css::specified::Time<NonNegative>>(tokens, state));
        }
        case PropertyId::TransitionProperty:
        {
          return CreateItemProperty(property, ConsumeSingleTransitionPropertyOrNone(tokens, state));
        }
        case PropertyId::TransitionTimingFunction:
        {
          return CreateItemProperty(property, ConsumeEasingFunction(tokens, state));
        }
        case PropertyId::TransitionBehavior:
        {
          return CreateItemProperty(property,
                                    ConsumeSpecified<css::specified::TransitionBehavior>(tokens, state));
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

    Array<Maybe<Property>, maxLonghandCount> longhands;
    auto shorthandProperties = shorthand.Properties();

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

          if (auto value = ConsumeTransitionValueForShorthand(shorthandProperties[i]))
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
        if (!parsedLonghand[i])
        {
          AppendItems(longhands[i], CreateInitialItemProperty(shorthandProperties[i]));
        }
        parsedLonghand[i] = false;
      }
    } while (ConsumeComma(tokens));

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      if (!IsValidTransitionPropertyList(*longhands[i]))
      {
        return false;
      }
    }

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      result.AddPropertyForCurrentShorthand(state, shorthandProperties[i], krys::move(longhands[i]));
    }

    return tokens.IsAtEnd();
  }
}
