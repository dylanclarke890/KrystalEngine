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

#include "Krystal.Web/CSS/FillStroke/Computed/StrokeDasharray.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/Internals/StrokeLength.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/StrokeDasharray.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <ranges>

namespace krys::web::css
{
  KRYS_NODISCARD static computed::StrokeDasharrayValue
    ConvertDash(const ComputationContext &context, const specified::StrokeLength<NonNegative> &dash) noexcept
  {
    using Length = computed::StrokeDasharrayValueLength;
    return krys::SwitchOn(
      dash, [&](const specified::LengthPercentage<NonNegative> &length)
      { return computed::StrokeDasharrayValue {Length {ToComputed(length, context)}}; },
      // A number is in pixels.
      [&](const specified::Number<NonNegative> &number)
      {
        return computed::StrokeDasharrayValue {
          Length {Length::Fixed {static_cast<float>(ToComputed(number, context).Value)}}};
      });
  }
}

namespace krys::web::css::traits
{
  computed::StrokeDasharray
    ToComputed<computed::StrokeDasharray>::operator()(const specified::StrokeDasharray &value,
                                                      const ComputationContext &context) noexcept
  {
    using Dashes = CommaSeparated<SmallList<specified::StrokeLength<NonNegative>, 0>>;
    const auto *dashes = std::get_if<Dashes>(&value);
    if (!dashes)
    {
      return keywords::None {};
    }
    return computed::StrokeDasharrayList {
      std::from_range,
      *dashes | std::views::transform([&](const auto &dash) { return ConvertDash(context, dash); })};
  }

  computed::StrokeDasharray
    Blend<computed::StrokeDasharray>::operator()(const computed::StrokeDasharray &a,
                                                 const computed::StrokeDasharray &b,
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

    return computed::StrokeDasharrayList(
      std::from_range,
      std::views::iota(0uz, resultLength)
        | std::views::transform([&](auto i) { return css::Blend(a[i % aLength], b[i % bLength], context); }));
  }
}
