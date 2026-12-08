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

#include "Krystal.Web/Css/FillStroke/Computed/SVGStrokeDasharray.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::style
{
  using namespace css::literals;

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

namespace krys::web::css
{
  KRYS_NODISCARD static computed::SVGStrokeDasharrayValue
    ConvertDash(const style::BuilderState &state, const specified::StrokeLength<NonNegative> &dash) noexcept
  {
    using Length = computed::SVGStrokeDasharrayValueLength;
    return krys::SwitchOn(
      dash, [&](const specified::LengthPercentage<NonNegative> &length)
      { return computed::SVGStrokeDasharrayValue {Length {ConvertToComputed(length, state)}}; },
      // A number is in pixels.
      [&](const specified::Number<NonNegative> &number)
      {
        return computed::SVGStrokeDasharrayValue {
          Length {Length::Fixed {static_cast<float>(ConvertToComputed(number, state).Value)}}};
      });
  }

  computed::SVGStrokeDasharray
    ToComputed<computed::SVGStrokeDasharray>::operator()(const specified::StrokeDasharray &value,
                                                         const style::BuilderState &state) noexcept
  {
    using Dashes = CommaSeparatedList<specified::StrokeLength<NonNegative>>;
    const auto *dashes = std::get_if<Dashes>(&value);
    if (!dashes)
    {
      return keywords::None {};
    }
    return computed::SVGStrokeDasharrayList {
      std::from_range,
      dashes->Value | std::views::transform([&](const auto &dash) { return ConvertDash(state, dash); })};
  }
}
