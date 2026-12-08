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

#include "Krystal.Web/Css/Masking/Computed/MaskBorderOutset.hpp"

#include "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::MaskBorderOutset
    traits::ToComputed<computed::MaskBorderOutset>::operator()(const specified::BorderImageOutset &outset,
                                                               const style::BuilderState &state) noexcept
  {
    auto convert = [&](const specified::BorderImageOutsetValue &edge) -> computed::MaskBorderOutsetValue
    {
      return krys::SwitchOn(
        edge,
        [&](const computed::MaskBorderOutsetValue::Length::CSS &numeric) -> computed::MaskBorderOutsetValue
        { return css::ToComputed<computed::MaskBorderOutsetValue::Length>(numeric, state); },
        [&](const computed::MaskBorderOutsetValue::Number::CSS &numeric) -> computed::MaskBorderOutsetValue
        { return css::ToComputed<computed::MaskBorderOutsetValue::Number>(numeric, state); });
    };
    return computed::MaskBorderOutset {convert(outset.Values->Top()), convert(outset.Values->Right()),
                                       convert(outset.Values->Bottom()), convert(outset.Values->Left())};
  }

  inline bool traits::Blend<computed::MaskBorderOutsetValue>::CanBlend(
    const computed::MaskBorderOutsetValue &a, const computed::MaskBorderOutsetValue &b) noexcept
  {
    return a.HasSameType(b);
  }

  inline bool traits::Blend<computed::MaskBorderOutsetValue>::RequiresInterpolationForAccumulativeIteration(
    const computed::MaskBorderOutsetValue &a, const computed::MaskBorderOutsetValue &b) noexcept
  {
    return !a.HasSameType(b);
  }

  inline computed::MaskBorderOutsetValue
    traits::Blend<computed::MaskBorderOutsetValue>::operator()(const computed::MaskBorderOutsetValue &a,
                                                               const computed::MaskBorderOutsetValue &b,
                                                               const BlendingContext &context) noexcept
  {
    if (!a.HasSameType(b))
    {
      return computed::MaskBorderOutsetValue {0_css_px};
    }

    if (!context.Progress && context.IsReplace())
    {
      return a;
    }
    if (context.Progress == 1 && context.IsReplace())
    {
      return b;
    }

    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> computed::MaskBorderOutsetValue
                          { return css::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> computed::MaskBorderOutsetValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool traits::Blend<computed::MaskBorderOutset>::CanBlend(const computed::MaskBorderOutset &a,
                                                           const computed::MaskBorderOutset &b) noexcept
  {
    return css::CanBlend(a.Values, b.Values);
  }

  bool traits::Blend<computed::MaskBorderOutset>::RequiresInterpolationForAccumulativeIteration(
    const computed::MaskBorderOutset &a, const computed::MaskBorderOutset &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Values, b.Values);
  }

  computed::MaskBorderOutset
    traits::Blend<computed::MaskBorderOutset>::operator()(const computed::MaskBorderOutset &a,
                                                          const computed::MaskBorderOutset &b,
                                                          const BlendingContext &context) noexcept
  {
    return computed::MaskBorderOutset {css::Blend(a.Values, b.Values, context)};
  }
}
