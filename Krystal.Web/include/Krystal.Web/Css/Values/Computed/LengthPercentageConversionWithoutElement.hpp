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

#pragma once

#include "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::style
{
  /// @brief Converts @p value where there's no element to resolve it against; null if it needs one.
  // FIXME: Resolve against the element instead: build the conversion data from its renderer's style, the
  // document element's, the parent's and the render view.
  template <css::computed::LengthPercentageValue T>
  KRYS_NODISCARD Maybe<T>
    ConvertToComputedWithoutElement(const css::specified::LengthPercentage<> &value) noexcept
  {
    const auto literal = value.GetLiteral();
    if (!literal)
    {
      return null;
    }
    if (literal->Unit == css::LengthPercentageUnit::Px)
    {
      return T {typename T::Fixed {css::ClampToRange<T::Fixed::Range, float>(
        literal->Value, style::MinValueForCssLength, style::MaxValueForCssLength)}};
    }
    if (literal->Unit == css::LengthPercentageUnit::Percentage)
    {
      return T {typename T::Percentage {css::ClampToRange<T::Percentage::Range, float>(literal->Value)}};
    }
    return null;
  }
}
