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

#include "Krystal.Web/Css/Modules/Fonts/Computed/FontVariantNumeric.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Fonts/Specified/FontVariantNumeric.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::FontVariantNumeric
    CSSValueConversion<css::computed::FontVariantNumeric>::operator()(BuilderState &state,
                                                                      const css::Value &value) noexcept
  {
    using Computed = css::computed::FontVariantNumeric;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::FontVariantNumeric>>(state, value);
    if (!typed)
    {
      return css::keywords::Normal {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::Normal) -> Computed { return css::keywords::Normal {}; },
      [](const css::specified::FontVariantNumericKeywords &numeric) -> Computed
      {
        auto figure = FontVariantNumericFigure::Normal;
        if (numeric.Figure)
        {
          figure = numeric.Figure->index() == 0 ? FontVariantNumericFigure::LiningNumbers
                                                : FontVariantNumericFigure::OldStyleNumbers;
        }
        auto spacing = FontVariantNumericSpacing::Normal;
        if (numeric.Spacing)
        {
          spacing = numeric.Spacing->index() == 0 ? FontVariantNumericSpacing::ProportionalNumbers
                                                  : FontVariantNumericSpacing::TabularNumbers;
        }
        auto fraction = FontVariantNumericFraction::Normal;
        if (numeric.Fraction)
        {
          fraction = numeric.Fraction->index() == 0 ? FontVariantNumericFraction::DiagonalFractions
                                                    : FontVariantNumericFraction::StackedFractions;
        }
        auto ordinal = numeric.Ordinal ? FontVariantNumericOrdinal::Yes : FontVariantNumericOrdinal::Normal;
        auto slashedZero =
          numeric.SlashedZero ? FontVariantNumericSlashedZero::Yes : FontVariantNumericSlashedZero::Normal;
        return Computed::Platform {figure, spacing, fraction, ordinal, slashedZero};
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::FontVariantNumeric>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::FontVariantNumeric &value) noexcept
  {
    using css::specified::FontVariantNumeric;
    // The computed value's tuple holds the specified keywords' members.
    auto specified =
      value.SwitchOn([](css::keywords::Normal) -> FontVariantNumeric { return {css::keywords::Normal {}}; },
                     [](const auto &tuple) -> FontVariantNumeric
                     {
                       return {css::specified::FontVariantNumericKeywords {
                         get<0>(tuple), get<1>(tuple), get<2>(tuple), get<3>(tuple), get<4>(tuple)}};
                     });
    return css::TypedValue<FontVariantNumeric>::Create(krys::move(specified));
  }
}
