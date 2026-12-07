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
#include "Krystal.Web/Css/Modules/Flexbox/Specified/FlexBasis.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeFlexBasis(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::FlexBasis;
    auto size = MetaConsumer<keywords::Content, keywords::Auto, keywords::MinContent, keywords::MaxContent,
                             keywords::FitContent, keywords::Stretch,
                             css::specified::LengthPercentage<NonNegativeUnzoomed>>::
      Consume(tokens, state, {},
              {.AnchorSizePolicy = AllowAnchorSize(false), .UnitlessZeroLength = AllowUnitlessZero(true)},
              [](auto value) -> RefPtr<Value>
              { return TypedValue<FlexBasis>::Create(FlexBasis {krys::move(value)}); });
    return size ? *size : nullptr;
  }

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

    using css::specified::FlexBasis;
    using BasisLength = css::specified::LengthPercentage<NonNegativeUnzoomed>;

    using Factor = css::specified::NonNegativeNumber;
    auto createFactor = [](double factor)
    {
      return TypedValue<Factor>::Create(Factor {factor});
    };

    RefPtr<Value> flexGrow;
    RefPtr<Value> flexShrink;
    RefPtr<Value> flexBasis;

    if (tokens.Peek().ValueId() == ValueId::None)
    {
      flexGrow = createFactor(0);
      flexShrink = createFactor(0);
      flexBasis = TypedValue<FlexBasis>::Create(FlexBasis {keywords::Auto {}});

      tokens.Discard();
      tokens.DiscardWhitespace();
    }
    else
    {
      size_t index = 0uz;
      while (!tokens.IsAtEnd() && index++ < 3uz)
      {
        if (auto number = MetaConsumer<Factor>::Consume(tokens, state))
        {
          if (!flexGrow)
          {
            flexGrow = TypedValue<Factor>::Create(krys::move(*number));
          }
          else if (!flexShrink)
          {
            flexShrink = TypedValue<Factor>::Create(krys::move(*number));
          }
          else if (number->IsKnownZero()) // flex only allows a basis of 0 (sans units) if flex-grow and
                                          // flex-shrink values have already been set.
          {
            flexBasis = TypedValue<FlexBasis>::Create(FlexBasis {BasisLength {0_css_px}});
          }
          else
          {
            return false;
          }
        }
        else if (!flexBasis)
        {
          flexBasis = ConsumeFlexBasis(tokens, state);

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
        flexGrow = createFactor(1);
      }

      if (!flexShrink)
      {
        flexShrink = createFactor(1);
      }

      // FIXME: Using % here is a hack to work around intrinsic sizing implementation being
      // a mess (e.g., turned off for nested column flexboxes, failing to relayout properly even
      // if turned back on for nested columns, etc.). We have layout test coverage of both
      // scenarios.
      if (!flexBasis)
      {
        flexBasis = TypedValue<FlexBasis>::Create(FlexBasis {BasisLength {0_css_percentage}});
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
