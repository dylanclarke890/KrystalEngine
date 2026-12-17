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

#include "Krystal.Web/CSS/Borders/Computed/BorderImageSlice.hpp"

#include "Krystal.Web/CSS/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::BorderImageSlice
    ToComputed<computed::BorderImageSlice>::operator()(const specified::BorderImageSlice &slice,
                                                       const ComputationContext &context) noexcept
  {
    auto convert = [&](const specified::BorderImageSliceValue &edge) -> computed::BorderImageSliceValue
    {
      return krys::SwitchOn(
        edge,
        [&](const computed::BorderImageSliceValue::Number::CSS &numeric) -> computed::BorderImageSliceValue
        { return css::ToComputed<computed::BorderImageSliceValue::Number>(numeric, context); },
        [&](
          const computed::BorderImageSliceValue::Percentage::CSS &numeric) -> computed::BorderImageSliceValue
        { return css::ToComputed<computed::BorderImageSliceValue::Percentage>(numeric, context); });
    };
    return computed::BorderImageSlice {convert(slice.Values()->Top()), convert(slice.Values()->Right()),
                                       convert(slice.Values()->Bottom()), convert(slice.Values()->Left()),
                                       slice.Fill()};
  }

  inline bool
    Blend<computed::BorderImageSliceValue>::CanBlend(const computed::BorderImageSliceValue &a,
                                                     const computed::BorderImageSliceValue &b) noexcept
  {
    return a.HasSameType(b);
  }

  inline bool Blend<computed::BorderImageSliceValue>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageSliceValue &a, const computed::BorderImageSliceValue &b) noexcept
  {
    return !a.HasSameType(b);
  }

  inline computed::BorderImageSliceValue
    Blend<computed::BorderImageSliceValue>::operator()(const computed::BorderImageSliceValue &a,
                                                       const computed::BorderImageSliceValue &b,
                                                       const BlendingContext &context) noexcept
  {
    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> computed::BorderImageSliceValue
                          { return css::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> computed::BorderImageSliceValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool Blend<computed::BorderImageSlice>::CanBlend(const computed::BorderImageSlice &a,
                                                   const computed::BorderImageSlice &b) noexcept
  {
    return a.Fill == b.Fill && css::CanBlend(a.Values, b.Values);
  }

  bool Blend<computed::BorderImageSlice>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageSlice &a, const computed::BorderImageSlice &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Values, b.Values);
  }

  computed::BorderImageSlice
    Blend<computed::BorderImageSlice>::operator()(const computed::BorderImageSlice &a,
                                                  const computed::BorderImageSlice &b,
                                                  const BlendingContext &context) noexcept
  {
    return computed::BorderImageSlice {css::Blend(a.Values, b.Values, context), a.Fill};
  }
}
