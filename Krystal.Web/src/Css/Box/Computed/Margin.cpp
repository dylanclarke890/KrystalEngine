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

#include "Krystal.Web/Css/Box/Computed/Margin.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"

namespace krys::web::css
{
  /// @brief Margins in font-relative units grow with the text zoom, and those in absolute ones don't.
  KRYS_NODISCARD static ToLengthConversionData MarginConversionData(const style::BuilderState &state,
                                                                    bool isFontIndependentLength) noexcept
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
    else if (!style::EvaluationTimeZoomEnabled(state))
    {
      usedZoom = state.Style().UsedZoom();
    }
    return state.CssToLengthConversionData().CopyWithAdjustedZoom(
      usedZoom, computed::MarginEdge::Fixed::Range.ZoomOptions);
  }
}

namespace krys::web::css::traits
{
  computed::MarginEdge ToComputed<computed::MarginEdge>::operator()(const specified::MarginEdge &value,
                                                                    const style::BuilderState &state) noexcept
  {
    using computed::MarginEdge;
    using SpecifiedNumeric = MarginEdge::LengthPercentage::CSS;
    return krys::SwitchOn(
      value,
      [&](const SpecifiedNumeric &numeric) -> MarginEdge
      {
        return krys::SwitchOn(
          numeric,
          [&](const SpecifiedNumeric::Literal &literal) -> MarginEdge
          {
            auto conversionData =
              MarginConversionData(state, IsFontIndependentLength(ToUnitType(literal.Unit)));
            auto computed = css::ToComputed(SpecifiedNumeric {literal}, conversionData);
            if (literal.Unit == LengthUnit::QuirkyEm)
            {
              return krys::SwitchOn(
                computed, [](const MarginEdge::Fixed &fixed) { return MarginEdge {fixed, true}; },
                [](const auto &other) { return MarginEdge {other}; });
            }
            return MarginEdge {computed};
          },
          [&](const SpecifiedNumeric::Calc &calc) -> MarginEdge
          {
            ComputedStyleDependencies dependencies;
            calc.Calc().CollectDependencies(dependencies);
            bool isFontIndependent = IsLength(calc.Calc().PrimitiveType()) && dependencies.Properties.empty()
                                     && dependencies.RootProperties.empty()
                                     && !dependencies.ViewportDimensions && !dependencies.ContainerDimensions
                                     && !dependencies.Anchors;
            return MarginEdge {
              css::ToComputed(SpecifiedNumeric {calc}, MarginConversionData(state, isFontIndependent))};
          });
      },
      [](keywords::Auto keyword) -> MarginEdge { return keyword; });
  }
}
