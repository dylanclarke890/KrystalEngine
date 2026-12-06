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

#include "Krystal.Web/Css/Modules/Flexbox/FlexboxParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeFlexShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                            PropertyParserResult &result) noexcept
  {
    // <'flex'>        = none | [ <'flex-grow'> <'flex-shrink'>? || <'flex-basis'> ]
    // <'flex-grow'>   = <number [0,∞]>
    //     NOTE: When omitted from shorthand, it is set to 1.
    // <'flex-shrink'> = <number [0,∞]>
    //     NOTE: When omitted from shorthand, it is set to 1.
    // <'flex-basis'>  = content | <'width'>
    //    NOTE: When omitted from shorthand, it is set to 0.
    // https://drafts.csswg.org/css-flexbox/#propdef-flex

    auto IsFlexBasisIdent = [](ValueId id)
    {
      switch (id)
      {
        case ValueId::Auto:
        case ValueId::Content:
        case ValueId::MinContent:
        case ValueId::MaxContent:
        case ValueId::Stretch:
        case ValueId::FitContent:
        {
          return true;
        }
        default:
        {
          return false;
        }
      }
    };

    RefPtr<PrimitiveValue> flexGrow;
    RefPtr<PrimitiveValue> flexShrink;
    RefPtr<PrimitiveValue> flexBasis;

    if (tokens.Peek().ValueId() == ValueId::None)
    {
      flexGrow = PrimitiveValue::Create(0);
      flexShrink = PrimitiveValue::Create(0);
      flexBasis = PrimitiveValue::Create(ValueId::Auto);

      tokens.Discard();
      tokens.DiscardWhitespace();
    }
    else
    {
      size_t index = 0uz;
      while (!tokens.IsAtEnd() && index++ < 3uz)
      {
        if (auto number =
              PrimitiveValueResolver<css::specified::Number<NonNegative>>::ConsumeAndResolve(tokens, state))
        {
          if (!flexGrow)
          {
            flexGrow = krys::move(number);
          }
          else if (!flexShrink)
          {
            flexShrink = krys::move(number);
          }
          else if (number->IsZero() == true) // flex only allows a basis of 0 (sans units) if flex-grow and
                                             // flex-shrink values have already been set.
          {
            flexBasis = PrimitiveValue::Create(0, UnitType::px);
          }
          else
          {
            return false;
          }
        }
        else if (!flexBasis)
        {
          if (IsFlexBasisIdent(tokens.Peek().ValueId()))
          {
            flexBasis = ConsumeIdent(tokens);
          }

          if (!flexBasis)
          {
            flexBasis =
              PrimitiveValueResolver<css::specified::LengthPercentage<NonNegative>>::ConsumeAndResolve(tokens,
                                                                                                       state);
          }

          if (index == 2uz && !tokens.IsAtEnd())
          {
            return false;
          }
        }
      }
      if (index == 0uz)
      {
        return false;
      }

      if (!flexGrow)
      {
        flexGrow = PrimitiveValue::Create(1);
      }

      if (!flexShrink)
      {
        flexShrink = PrimitiveValue::Create(1);
      }

      // FIXME: Using % here is a hack to work around intrinsic sizing implementation being
      // a mess (e.g., turned off for nested column flexboxes, failing to relayout properly even
      // if turned back on for nested columns, etc.). We have layout test coverage of both
      // scenarios.
      if (!flexBasis)
      {
        flexBasis = PrimitiveValue::Create(0, UnitType::Percentage);
      }
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::FlexGrow, krys::move(flexGrow));
    result.AddPropertyForCurrentShorthand(state, PropertyId::FlexShrink, krys::move(flexShrink));
    result.AddPropertyForCurrentShorthand(state, PropertyId::FlexBasis, krys::move(flexBasis));

    return true;
  }
}
