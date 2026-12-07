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
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Easing/EasingParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/SingleTransitionProperty.hpp"
#include "Krystal.Web/Css/Modules/Transitions/Specified/TransitionBehavior.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TimeDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    KRYS_NODISCARD RefPtr<Value> ConsumeSingleTransitionPropertyIdent(TokenRange &tokens,
                                                                      const Token &token) noexcept
    {
      using css::specified::SingleTransitionProperty;
      if (ConsumeIdentRaw<ValueId::All>(tokens))
      {
        return TypedValue<SingleTransitionProperty>::Create(SingleTransitionProperty {keywords::All {}});
      }

      if (auto property = token.PropertyId(); property != PropertyId::Invalid)
      {
        tokens.Discard();
        tokens.DiscardWhitespace();

        return TypedValue<SingleTransitionProperty>::Create(
          SingleTransitionProperty {PropertyIdentifier {property}});
      }

      if (auto name = ConsumeCustomIdentRaw(tokens))
      {
        return TypedValue<SingleTransitionProperty>::Create(
          SingleTransitionProperty {CustomIdentifier {CSSOMStringAtom {*name}}});
      }
      return nullptr;
    }
  }

  RefPtr<Value> ConsumeSingleTransitionPropertyOrNone(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // This variant of ConsumeSingleTransitionProperty is used for the slightly different
    // parse rules used for the 'transition' shorthand which allows 'none':
    //
    // <single-transition-or-none> = [ none | <single-transition-property> ]
    // https://drafts.csswg.org/css-transitions/#single-transition-property

    auto &token = tokens.Peek();
    if (token.Type() != TokenType::Ident)
    {
      return nullptr;
    }

    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<css::specified::SingleTransitionProperty>::Create(
        css::specified::SingleTransitionProperty {keywords::None {}});
    }

    return ConsumeSingleTransitionPropertyIdent(tokens, token);
  }

  RefPtr<Value> ConsumeSingleTransitionProperty(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // "The <custom-ident> production in <single-transition-property> also excludes the keyword
    // none, in addition to the keywords always excluded from <custom-ident>."
    //
    // <single-transition-property> = all | <custom-ident>;
    // https://drafts.csswg.org/css-transitions/#single-transition-property

    auto &token = tokens.Peek();
    if (token.Type() != TokenType::Ident)
    {
      return nullptr;
    }

    if (token.ValueId() == ValueId::None)
    {
      return nullptr;
    }

    return ConsumeSingleTransitionPropertyIdent(tokens, token);
  }

  RefPtr<Value> ConsumeTransitionProperty(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'transition-property'> = none | <single-transition-property>#
    // https://drafts.csswg.org/css-transitions-1/#propdef-transition-property
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<css::specified::SingleTransitionProperty>::Create(
        css::specified::SingleTransitionProperty {keywords::None {}});
    }
    return ConsumeListSeparatedBy<',', ListBounds::MinimumOf(1), ListOptimization::SingleValue, ValueList>(
      tokens, [](TokenRange &tokens, PropertyParserState &state)
      { return ConsumeSingleTransitionProperty(tokens, state); }, state);
  }

  bool ConsumeTransitionShorthand(TokenRange &tokens, PropertyParserState &state,
                                  const PropertyShorthand &shorthand, PropertyParserResult &result) noexcept
  {
    auto IsValidTransitionPropertyList = [](PropertyId property, const ValueListBuilder &valueList)
    {
      // If there is more than one <single-transition> in the shorthand, and any of the transitions
      // has none as the <single-transition-property>, then the declaration is invalid.
      if (property != PropertyId::TransitionProperty || valueList.size() < 2)
      {
        return true;
      }

      for (auto &value : valueList)
      {
        if (value->ValueId() == ValueId::None)
        {
          return false;
        }
      }

      return true;
    };

    auto ConsumeTransitionValueForShorthand = [&](PropertyId property) -> RefPtr<Value>
    {
      switch (property)
      {
        case PropertyId::TransitionDelay:
        {
          return ConsumeTypedValue<css::specified::Time<>>(tokens, state);
        }
        case PropertyId::TransitionDuration:
        {
          return ConsumeTypedValue<css::specified::Time<NonNegative>>(tokens, state);
        }
        case PropertyId::TransitionProperty:
        {
          return ConsumeSingleTransitionPropertyOrNone(tokens, state);
        }
        case PropertyId::TransitionTimingFunction:
        {
          return ConsumeEasingFunction(tokens, state);
        }
        case PropertyId::TransitionBehavior:
        {
          return ConsumeTypedValue<css::specified::TransitionBehavior>(tokens, state);
        }
        default:
        {
          krys_debug_assert(false);
          return nullptr;
        }
      }
    };

    const size_t longhandCount = shorthand.Size();
    const size_t maxLonghandCount = 11uz;
    krys_debug_assert(longhandCount <= maxLonghandCount);

    Array<ValueListBuilder, maxLonghandCount> longhands;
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
            longhands[i].push_back(ShareRef(*value));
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
          longhands[i].push_back(ShareRef(PrimitiveValue::ImplicitInitialValue()));
        }
        parsedLonghand[i] = false;
      }
    } while (ConsumeComma(tokens));

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      if (!IsValidTransitionPropertyList(shorthandProperties[i], longhands[i]))
      {
        return false;
      }
    }

    for (size_t i = 0uz; i < longhandCount; ++i)
    {
      result.AddPropertyForCurrentShorthand(state, shorthandProperties[i],
                                            ValueList::CreateCommaSeparated(krys::move(longhands[i])));
    }

    return tokens.IsAtEnd();
  }
}
