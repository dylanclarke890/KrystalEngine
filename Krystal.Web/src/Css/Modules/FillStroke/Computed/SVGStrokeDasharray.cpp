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

#include "Krystal.Web/Css/Modules/FillStroke/Computed/SVGStrokeDasharray.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  css::computed::SVGStrokeDasharrayValue
    CSSValueConversion<css::computed::SVGStrokeDasharrayValue>::operator()(BuilderState &state,
                                                                           const css::Value &value) noexcept
  {
    auto *primitiveValue = RequiredDowncast<css::PrimitiveValue>(state, value);
    if (!primitiveValue)
    {
      return 0_css_px;
    }

    if (primitiveValue->IsNumberOrInteger())
    {
      return css::computed::SVGStrokeDasharrayValueLength {
        css::computed::SVGStrokeDasharrayValueLength::Fixed {
          ConvertCSSValueToStyle<css::computed::Number<css::All, float>>(state, *primitiveValue).Value}};
    }
    return ConvertCSSValueToStyle<css::computed::SVGStrokeDasharrayValueLength>(state, *primitiveValue);
  }

  // MARK: - Blending
  css::computed::SVGStrokeDasharray
    Blending<css::computed::SVGStrokeDasharray>::Blend(const css::computed::SVGStrokeDasharray &a,
                                                       const css::computed::SVGStrokeDasharray &b,
                                                       const BlendingContext &context) noexcept
  {
    auto aLength = a.size();
    auto bLength = b.size();
    if (!aLength || !bLength)
    {
      return context.Progress < 0.5 ? a : b;
    }

    auto resultLength = aLength;
    if (aLength != bLength)
    {
      if (!(std::max(aLength, bLength) % std::min(aLength, bLength)))
      {
        resultLength = std::max(aLength, bLength);
      }
      else
      {
        resultLength = aLength * bLength;
      }
    }

    return css::computed::SVGStrokeDasharrayList(
      std::from_range, std::views::iota(0uz, resultLength)
                         | std::views::transform(
                           [&](auto i) { return style::Blend(a[i % aLength], b[i % bLength], context); }));
  }
}
