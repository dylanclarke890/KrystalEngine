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

#include "Krystal.Web/Css/Borders/Computed/BorderImageWidth.hpp"

#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::BorderImageWidth
    traits::ToComputed<computed::BorderImageWidth>::operator()(const specified::BorderImageWidth &width,
                                                               const style::BuilderState &state) noexcept
  {
    auto convert = [&](const specified::BorderImageWidthValue &edge) -> computed::BorderImageWidthValue
    {
      return krys::SwitchOn(
        edge, [](const keywords::Auto &keyword) -> computed::BorderImageWidthValue { return keyword; },
        [&](const specified::LengthPercentage<NonNegative> &length) -> computed::BorderImageWidthValue
        { return computed::BorderImageWidthValue::LengthPercentage {css::ToComputed(length, state)}; },
        [&](const specified::Number<NonNegative> &number) -> computed::BorderImageWidthValue
        { return css::ToComputed<computed::BorderImageWidthValue::Number>(number, state); });
    };
    return computed::BorderImageWidth {convert(width.Values->Top()), convert(width.Values->Right()),
                                       convert(width.Values->Bottom()), convert(width.Values->Left())};
  }

  inline bool traits::Blend<computed::BorderImageWidthValue>::CanBlend(
    const computed::BorderImageWidthValue &a, const computed::BorderImageWidthValue &b) noexcept
  {
    if (a.HasSameType(b))
    {
      return true;
    }

    return (a.IsLengthPercentage() || a.IsNumber()) && (b.IsLengthPercentage() || b.IsNumber())
           && a.IsNumber() == b.IsNumber();
  }

  inline bool traits::Blend<computed::BorderImageWidthValue>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageWidthValue &a, const computed::BorderImageWidthValue &b) noexcept
  {
    return a.IsCalculated() || b.IsCalculated() || !a.HasSameType(b);
  }

  inline computed::BorderImageWidthValue
    traits::Blend<computed::BorderImageWidthValue>::operator()(const computed::BorderImageWidthValue &a,
                                                               const computed::BorderImageWidthValue &b,
                                                               const BlendingContext &context) noexcept
  {
    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> computed::BorderImageWidthValue
                          { return css::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> computed::BorderImageWidthValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool traits::Blend<computed::BorderImageWidth>::CanBlend(const computed::BorderImageWidth &a,
                                                           const computed::BorderImageWidth &b) noexcept
  {
    return css::CanBlend(a.Values, b.Values);
  }

  bool traits::Blend<computed::BorderImageWidth>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageWidth &a, const computed::BorderImageWidth &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Values, b.Values);
  }

  computed::BorderImageWidth
    traits::Blend<computed::BorderImageWidth>::operator()(const computed::BorderImageWidth &a,
                                                          const computed::BorderImageWidth &b,
                                                          const BlendingContext &context) noexcept
  {
    return computed::BorderImageWidth {css::Blend(a.Values, b.Values, context)};
  }
}
