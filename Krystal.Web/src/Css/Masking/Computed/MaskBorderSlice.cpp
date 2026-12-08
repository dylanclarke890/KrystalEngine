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

#include "Krystal.Web/Css/Masking/Computed/MaskBorderSlice.hpp"

#include "Krystal.Web/Css/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::MaskBorderSlice
    traits::ToComputed<computed::MaskBorderSlice>::operator()(const specified::BorderImageSlice &slice,
                                                              const style::BuilderState &state) noexcept
  {
    auto convert = [&](const specified::BorderImageSliceValue &edge) -> computed::MaskBorderSliceValue
    {
      return krys::SwitchOn(
        edge,
        [&](const computed::MaskBorderSliceValue::Number::CSS &numeric) -> computed::MaskBorderSliceValue
        { return css::ToComputed<computed::MaskBorderSliceValue::Number>(numeric, state); },
        [&](const computed::MaskBorderSliceValue::Percentage::CSS &numeric) -> computed::MaskBorderSliceValue
        { return css::ToComputed<computed::MaskBorderSliceValue::Percentage>(numeric, state); });
    };
    return computed::MaskBorderSlice {convert(slice.Values->Top()), convert(slice.Values->Right()),
                                      convert(slice.Values->Bottom()), convert(slice.Values->Left()),
                                      slice.Fill};
  }

  inline bool
    traits::Blend<computed::MaskBorderSliceValue>::CanBlend(const computed::MaskBorderSliceValue &a,
                                                            const computed::MaskBorderSliceValue &b) noexcept
  {
    return a.HasSameType(b);
  }

  inline bool traits::Blend<computed::MaskBorderSliceValue>::RequiresInterpolationForAccumulativeIteration(
    const computed::MaskBorderSliceValue &a, const computed::MaskBorderSliceValue &b) noexcept
  {
    return !a.HasSameType(b);
  }

  inline computed::MaskBorderSliceValue
    traits::Blend<computed::MaskBorderSliceValue>::operator()(const computed::MaskBorderSliceValue &a,
                                                              const computed::MaskBorderSliceValue &b,
                                                              const BlendingContext &context) noexcept
  {
    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> computed::MaskBorderSliceValue
                          { return css::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> computed::MaskBorderSliceValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool traits::Blend<computed::MaskBorderSlice>::CanBlend(const computed::MaskBorderSlice &a,
                                                          const computed::MaskBorderSlice &b) noexcept
  {
    return a.Fill == b.Fill && css::CanBlend(a.Values, b.Values);
  }

  bool traits::Blend<computed::MaskBorderSlice>::RequiresInterpolationForAccumulativeIteration(
    const computed::MaskBorderSlice &a, const computed::MaskBorderSlice &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Values, b.Values);
  }

  computed::MaskBorderSlice
    traits::Blend<computed::MaskBorderSlice>::operator()(const computed::MaskBorderSlice &a,
                                                         const computed::MaskBorderSlice &b,
                                                         const BlendingContext &context) noexcept
  {
    return computed::MaskBorderSlice {css::Blend(a.Values, b.Values, context), a.Fill};
  }
}
