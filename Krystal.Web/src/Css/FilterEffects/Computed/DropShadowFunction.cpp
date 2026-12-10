/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/FilterEffects/Computed/DropShadowFunction.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/DropShadowFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"

namespace krys::web::css
{
  KRYS_NODISCARD specified::DropShadow ToSpecifiedDropShadow(const computed::DropShadowFilter &shadow,
                                                             const RenderStyle &style) noexcept
  {
    return {
      .Color = ToSpecified<specified::Color>(shadow.Colour, style),
      .Location = {ToSpecified(computed::Length<AllUnzoomed> {static_cast<float>(shadow.Location.X())},
                               style),
                   ToSpecified(computed::Length<AllUnzoomed> {static_cast<float>(shadow.Location.Y())},
                               style)},
      .StdDeviation =
        ToSpecified(computed::Length<NonNegativeUnzoomed> {static_cast<float>(shadow.StdDeviation)}, style),
    };
  }

  KRYS_NODISCARD computed::FilterValue CreateFilterValue(const specified::DropShadow &filter,
                                                         const StyleBuilderState &state) noexcept
  {
    const auto &zoomFactor = state.Style().UsedZoomForLength();
    int x = css::RoundForImpreciseConversion<int>(
      ToComputed(get<0>(filter.Location), state).ResolveZoom(zoomFactor));
    int y = css::RoundForImpreciseConversion<int>(
      ToComputed(get<1>(filter.Location), state).ResolveZoom(zoomFactor));
    int stdDeviation = filter.StdDeviation
                         ? css::RoundForImpreciseConversion<int>(
                             ToComputed(*filter.StdDeviation, state).ResolveZoom(zoomFactor))
                         : 0;
    auto color =
      filter.Color ? ToComputedColor(*filter.Color, state) : computed::Color {computed::CurrentColor {}};

    return computed::DropShadowFilter {
      .Location = {x, y}, .StdDeviation = stdDeviation, .Colour = krys::move(color)};
  }
}
