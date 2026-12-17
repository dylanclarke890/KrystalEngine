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

#include "Krystal.Web/CSS/Fonts/Computed/FontVariantNumeric.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontVariantNumeric.hpp"

namespace krys::web::css::traits
{
  computed::FontVariantNumeric
    ToComputed<computed::FontVariantNumeric>::operator()(const specified::FontVariantNumeric &value) noexcept
  {
    using Computed = computed::FontVariantNumeric;
    return krys::SwitchOn(
      value, [](keywords::Normal) -> Computed { return keywords::Normal {}; },
      [](const specified::FontVariantNumericKeywords &numeric) -> Computed
      {
        auto figure = FontVariantNumericFigure::Normal;
        if (numeric.Get<specified::NumericFigureValues>())
        {
          figure = numeric.Get<specified::NumericFigureValues>()->index() == 0
                     ? FontVariantNumericFigure::LiningNumbers
                     : FontVariantNumericFigure::OldStyleNumbers;
        }
        auto spacing = FontVariantNumericSpacing::Normal;
        if (numeric.Get<specified::NumericSpacingValues>())
        {
          spacing = numeric.Get<specified::NumericSpacingValues>()->index() == 0
                      ? FontVariantNumericSpacing::ProportionalNumbers
                      : FontVariantNumericSpacing::TabularNumbers;
        }
        auto fraction = FontVariantNumericFraction::Normal;
        if (numeric.Get<specified::NumericFractionValues>())
        {
          fraction = numeric.Get<specified::NumericFractionValues>()->index() == 0
                       ? FontVariantNumericFraction::DiagonalFractions
                       : FontVariantNumericFraction::StackedFractions;
        }
        auto ordinal = numeric.Get<keywords::Ordinal>() ? FontVariantNumericOrdinal::Yes
                                                        : FontVariantNumericOrdinal::Normal;
        auto slashedZero = numeric.Get<keywords::SlashedZero>() ? FontVariantNumericSlashedZero::Yes
                                                                : FontVariantNumericSlashedZero::Normal;
        return Computed::Platform {figure, spacing, fraction, ordinal, slashedZero};
      });
  }
}
