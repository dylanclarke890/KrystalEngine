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
#include "Krystal.Web/Css/Modules/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapperCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include <ranges>

namespace krys::web::style
{
  using namespace css::literals;

  // MARK: - Conversion
  KRYS_NODISCARD static css::computed::SVGStrokeDasharrayValue
    ConvertDash(BuilderState &state, const css::specified::StrokeLength<css::NonNegative> &dash) noexcept
  {
    using Length = css::computed::SVGStrokeDasharrayValueLength;
    return krys::SwitchOn(
      dash, [&](const css::specified::LengthPercentage<css::NonNegative> &length)
      { return css::computed::SVGStrokeDasharrayValue {Length {ConvertToStyle(length, state)}}; },
      // A number is in pixels.
      [&](const css::specified::Number<css::NonNegative> &number)
      {
        return css::computed::SVGStrokeDasharrayValue {
          Length {Length::Fixed {static_cast<float>(ConvertToStyle(number, state).Value)}}};
      });
  }

  css::computed::SVGStrokeDasharrayValue
    CSSValueConversion<css::computed::SVGStrokeDasharrayValue>::operator()(BuilderState &state,
                                                                           const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::StrokeWidth>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return 0_css_px;
    }

    return ConvertDash(state, *specified);
  }

  css::computed::SVGStrokeDasharray
    CSSValueConversion<css::computed::SVGStrokeDasharray>::operator()(BuilderState &state,
                                                                      const css::Value &value) noexcept
  {
    if (const auto *typed = DynamicDowncast<css::TypedValue<css::specified::StrokeDasharray>>(value))
    {
      using Dashes = css::CommaSeparatedList<css::specified::StrokeLength<css::NonNegative>>;
      if (const auto *dashes = std::get_if<Dashes>(&typed->Get()))
      {
        return css::computed::SVGStrokeDasharrayList {
          std::from_range,
          dashes->Value | std::views::transform([&](const auto &dash) { return ConvertDash(state, dash); })};
      }
      return css::keywords::None {};
    }

    // Computed values are still made as lists.
    if (value.ValueId() == css::ValueId::None)
    {
      return css::keywords::None {};
    }
    return ConvertCSSValueToStyle<css::computed::SVGStrokeDasharrayList>(state, value);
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
