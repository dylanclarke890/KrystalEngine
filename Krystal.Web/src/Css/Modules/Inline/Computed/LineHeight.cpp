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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::LineHeight
    CSSValueConversion<css::computed::LineHeight>::operator()(BuilderState &state, const css::Value &value,
                                                              float multiplier) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return css::keywords::Normal {};
    }

    return operator()(state, *primitiveValue, multiplier);
  }

  css::computed::LineHeight CSSValueConversion<css::computed::LineHeight>::operator()(
    BuilderState &state, const css::PrimitiveValue &primitiveValue, float multiplier) noexcept
  {
    auto valueID = primitiveValue.ValueId();
    if (valueID == css::ValueId::Normal || css::parse_property::IsSystemFontShorthand(valueID))
    {
      return css::keywords::Normal {};
    }

    auto conversionData = state.CssToLengthConversionData().CopyForLineHeight(state.ZoomWithTextZoomFactor());

    // If EvaluationTimeZoom is not enabled then we will scale the lengths in the
    // calc values when we create the CalculationValue below by using the zoom from conversionData.
    // To avoid double zooming when we evaluate the calc expression we need to make sure
    // we have a ZoomFactor of 1.0. Otherwise, we defer to whatever is on the conversionData
    // since EvaluationTimeZoom will set the appropriate value.
    auto zoomFactor = [&]
    {
      if (!state.Style().EvaluationTimeZoomEnabled())
      {
        return style::ZoomFactor {1.0f, state.Style().DeviceScaleFactor()};
      }
      return style::ZoomFactor {conversionData.Zoom(), state.Style().DeviceScaleFactor()};
    };

    if (primitiveValue.IsLength() || primitiveValue.IsCalcPercentageWithLength())
    {
      double fixedValue = 0;
      if (primitiveValue.IsLength())
      {
        fixedValue = primitiveValue.ResolveAsLength(conversionData);
      }
      else
      {
        fixedValue = primitiveValue.CalcValue()
                       ->CreateCalculationValue(conversionData, css::SymbolTable {})
                       ->Evaluate(state.Style().GetFontDescription().ComputedSizeForRangeZoomOption(
                                    conversionData.RangeZoomOption()),
                                  zoomFactor());
      }

      if (multiplier != 1.0f)
      {
        fixedValue *= multiplier;
      }

      return css::computed::LineHeight::Fixed {
        css::ClampToRange<css::computed::LineHeight::Fixed::Range, float>(
          fixedValue, style::MinValueForCssLength, style::MaxValueForCssLength)};
    }

    // Line-height percentages need to inherit as if they were Fixed pixel values. In the example:
    // <div style="font-size: 10px; line-height: 150%;"><div style="font-size: 100px;"></div></div>
    // the inner element should have line-height of 15px. However, in this example:
    // <div style="font-size: 10px; line-height: 1.5;"><div style="font-size: 100px;"></div></div>
    // the inner element should have a line-height of 150px. Therefore, we map percentages to Fixed
    // values and raw numbers to percentages.
    if (primitiveValue.IsPercentage())
    {
      // FIXME: percentage should not be restricted to an integer here.
      auto textZoom = EvaluationTimeZoomEnabled(state) ? conversionData.Zoom() : 1.0f;
      return css::computed::LineHeight::Fixed {
        css::ClampToRange<css::computed::LineHeight::Fixed::Range, float>(
          (state.Style().GetFontDescription().ComputedSizeForRangeZoomOption(conversionData.RangeZoomOption())
           * primitiveValue.ResolveAsPercentage<int>(conversionData) * textZoom)
            / 100.0,
          style::MinValueForCssLength, style::MaxValueForCssLength)};
    }

    if (primitiveValue.IsNumber())
    {
      return css::computed::LineHeight::Percentage {
        css::ClampToRange<css::computed::LineHeight::Percentage::Range, float>(
          primitiveValue.ResolveAsNumber(conversionData) * 100.0)};
    }

    state.SetCurrentPropertyInvalidAtComputedValueTime();
    return css::keywords::Normal {};
  }

  // MARK: - Blending
  bool Blending<css::computed::LineHeight>::CanBlend(const css::computed::LineHeight &a,
                                                     const css::computed::LineHeight &b) noexcept
  {
    return a.HasSameType(b) || (a.IsCalculated() && b.IsSpecified()) || (b.IsCalculated() && a.IsSpecified());
  }

  bool Blending<css::computed::LineHeight>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::LineHeight &a, const css::computed::LineHeight &b) noexcept
  {
    return !a.HasSameType(b) || a.IsCalculated() || b.IsCalculated();
  }

  css::computed::LineHeight
    Blending<css::computed::LineHeight>::Blend(const css::computed::LineHeight &a,
                                               const css::computed::LineHeight &b,
                                               const BlendingContext &context) noexcept
  {
    if (!a.IsSpecified() || !b.IsSpecified())
    {
      return context.Progress < 0.5 ? a : b;
    }

    if (a.IsCalculated() || b.IsCalculated() || !a.HasSameType(b))
    {
      return LengthWrapperBlendingSupport<css::computed::LineHeight>::BlendMixedSpecifiedTypes(a, b, context);
    }

    if (!context.Progress && context.IsReplace())
    {
      return a;
    }

    if (context.Progress == 1 && context.IsReplace())
    {
      return b;
    }

    auto resultType = b._value.Type();

    krys_debug_assert(resultType == css::computed::LineHeight::IndexForPercentage
                      || resultType == css::computed::LineHeight::IndexForFixed);

    if (resultType == css::computed::LineHeight::IndexForPercentage)
    {
      return style::Blend(css::computed::LineHeight::Percentage {a._value.Value()},
                          css::computed::LineHeight::Percentage {b._value.Value()}, context);
    }

    return style::Blend(css::computed::LineHeight::Fixed {a._value.Value()},
                        css::computed::LineHeight::Fixed {b._value.Value()}, context);
  }
}
