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

#include "Krystal.Web/CSS/FilterEffects/Computed/DropShadowFunction.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Types/DropShadowFunction.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthResolution.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css
{
  KRYS_NODISCARD specified::DropShadow ToSpecifiedDropShadow(const computed::DropShadowFilter &shadow,
                                                             const ComputedStyle &style) noexcept
  {
    return {Markable<specified::Color> {ToSpecified<specified::Color>(shadow.Colour, style)},
            specified::DropShadowLengths {
              ToSpecified(computed::Length<All> {static_cast<float>(shadow.Location.X())}),
              ToSpecified(computed::Length<All> {static_cast<float>(shadow.Location.Y())}),
              Markable<specified::Length<NonNegative>> {
                ToSpecified(computed::Length<NonNegative> {static_cast<float>(shadow.StdDeviation)})}}};
  }

  KRYS_NODISCARD computed::FilterValue CreateFilterValue(const specified::DropShadowFunction &function,
                                                         const ComputationContext &context) noexcept
  {
    const auto &filter = function.Parameters;
    const auto &lengths = filter.Lengths();
    // The lengths are without the zoom, which `ZoomedFilterFunction` applies when they're used.
    int x = css::RoundForImpreciseConversion<int>(ToComputed(lengths.X(), context).UnresolvedValue());
    int y = css::RoundForImpreciseConversion<int>(ToComputed(lengths.Y(), context).UnresolvedValue());
    int stdDeviation = lengths.StdDeviation()
                         ? css::RoundForImpreciseConversion<int>(
                             ToComputed(*lengths.StdDeviation(), context).UnresolvedValue())
                         : 0;
    auto color = filter.Color() ? ToComputedColor(*filter.Color(), context)
                                : computed::Color {computed::CurrentColor {}};

    return computed::DropShadowFilter {
      .Location = {x, y}, .StdDeviation = stdDeviation, .Colour = krys::move(color)};
  }
}
