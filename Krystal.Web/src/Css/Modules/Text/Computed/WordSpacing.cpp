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

#include "Krystal.Web/Css/Modules/Text/Computed/WordSpacing.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::WordSpacing
    CSSValueConversion<css::computed::WordSpacing>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    auto cssToLengthConversionDataWithTextZoomFactor = [](BuilderState &state) -> css::ToLengthConversionData
    {
      auto zoom = state.ZoomWithTextZoomFactor();
      if (zoom == state.CssToLengthConversionData().Zoom())
      {
        return state.CssToLengthConversionData();
      }
      return state.CssToLengthConversionData().CopyWithAdjustedZoom(
        zoom, css::computed::WordSpacing::Fixed::Range.ZoomOptions);
    };

    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::keywords::Normal {};
    }

    if (primitiveValue->ValueId() == css::ValueId::Normal)
    {
      return css::keywords::Normal {};
    }

    auto conversionData = state.UseSVGZoomRulesForLength()
                            ? state.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f)
                            : cssToLengthConversionDataWithTextZoomFactor(state);

    if (primitiveValue->IsLength())
    {
      return css::computed::WordSpacing {typename css::computed::WordSpacing::Fixed {
                                           css::ClampToRange<css::computed::WordSpacing::Fixed::Range, float>(
                                             primitiveValue->ResolveAsLength(conversionData),
                                             style::MinValueForCssLength, style::MaxValueForCssLength),
                                         },
                                         primitiveValue->Unit() == css::UnitType::QuirkyEm};
    }

    if (primitiveValue->IsPercentage())
    {
      return css::computed::WordSpacing {typename css::computed::WordSpacing::Percentage {
        css::ClampToRange<css::computed::WordSpacing::Percentage::Range, float>(
          primitiveValue->ResolveAsPercentage(conversionData)),
      }};
    }

    if (primitiveValue->IsCalcPercentageWithLength())
    {
      return css::computed::WordSpacing {typename css::computed::WordSpacing::Calc {
        primitiveValue->CalcValue()->CreateCalculationValue(conversionData, css::SymbolTable {})}};
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return css::keywords::Normal {};
  }
}
