/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Box/Computed/Margin.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Modules/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  /// @brief Margins in font-relative units grow with the text zoom, and those in absolute ones don't.
  KRYS_NODISCARD static css::ToLengthConversionData
    MarginConversionData(BuilderState &state, bool isFontIndependentLength) noexcept
  {
    if (state.UseSVGZoomRulesForLength())
    {
      return state.CssToLengthConversionData().CopyWithAdjustedZoom(1.0f);
    }

    auto usedZoom = 1.0f;
    if (!isFontIndependentLength)
    {
      usedZoom = state.ZoomWithTextZoomFactor();
    }
    else if (!EvaluationTimeZoomEnabled(state))
    {
      usedZoom = state.Style().UsedZoom();
    }
    return state.CssToLengthConversionData().CopyWithAdjustedZoom(
      usedZoom, css::computed::MarginEdge::Fixed::Range.ZoomOptions);
  }

  css::computed::MarginEdge
    CSSValueConversion<css::computed::MarginEdge>::operator()(BuilderState &state,
                                                              const css::Value &value) noexcept
  {
    using css::computed::MarginEdge;
    using Specified = css::specified::MarginEdge;
    using SpecifiedNumeric = MarginEdge::Specified::CSS;
    if (const auto *typed = DynamicDowncast<css::TypedValue<Specified>>(value))
    {
      return krys::SwitchOn(
        typed->Get(),
        [&](const Specified::Raw &raw) -> MarginEdge
        {
          auto conversionData =
            MarginConversionData(state, css::IsFontIndependentLength(css::ToUnitType(raw.Unit)));
          auto computed = ConvertToStyle(SpecifiedNumeric {raw}, conversionData);
          if (raw.Unit == css::LengthUnit::QuirkyEm)
          {
            return krys::SwitchOn(
              computed, [](const MarginEdge::Fixed &fixed) { return MarginEdge {fixed, true}; },
              [](const auto &other) { return MarginEdge {other}; });
          }
          return MarginEdge {computed};
        },
        [&](const Specified::Calc &calc) -> MarginEdge
        {
          auto primitiveValue = value.AsPrimitive();
          return MarginEdge {ConvertToStyle(
            SpecifiedNumeric {calc}, MarginConversionData(state, primitiveValue->IsFontIndependentLength()))};
        },
        [](css::keywords::Auto keyword) -> MarginEdge { return keyword; });
    }

    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::keywords::Auto {};
    }

    return operator()(state, *primitiveValue);
  }

  css::computed::MarginEdge CSSValueConversion<css::computed::MarginEdge>::operator()(
    BuilderState &state, const css::PrimitiveValue &primitiveValue) noexcept
  {
    if (primitiveValue.ValueId() == css::ValueId::Auto)
    {
      return css::keywords::Auto {};
    }

    auto conversionData = MarginConversionData(state, primitiveValue.IsFontIndependentLength());

    if (primitiveValue.IsLength())
    {
      return css::computed::MarginEdge {typename css::computed::MarginEdge::Fixed {
                                          css::ClampToRange<css::computed::MarginEdge::Fixed::Range, float>(
                                            primitiveValue.ResolveAsLength(conversionData),
                                            style::MinValueForCssLength, style::MaxValueForCssLength),
                                        },
                                        primitiveValue.Unit() == css::UnitType::QuirkyEm};
    }

    if (primitiveValue.IsPercentage())
    {
      return css::computed::MarginEdge {typename css::computed::MarginEdge::Percentage {
        css::ClampToRange<css::computed::MarginEdge::Percentage::Range, float>(
          primitiveValue.ResolveAsPercentage(conversionData)),
      }};
    }

    if (primitiveValue.IsCalcPercentageWithLength())
    {
      return css::computed::MarginEdge {typename css::computed::MarginEdge::Calc {
        primitiveValue.CalcValue()->CreateCalculationValue(conversionData, css::SymbolTable {})}};
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return css::keywords::Auto {};
  }
}
