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

#include "Krystal.Web/Css/Masking/Computed/MaskBorderWidth.hpp"

#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  inline bool Blending<css::computed::MaskBorderWidthValue>::CanBlend(
    const css::computed::MaskBorderWidthValue &a, const css::computed::MaskBorderWidthValue &b) noexcept
  {
    if (a.HasSameType(b))
    {
      return true;
    }

    return (a.IsLengthPercentage() || a.IsNumber()) && (b.IsLengthPercentage() || b.IsNumber())
           && a.IsNumber() == b.IsNumber();
  }

  inline bool Blending<css::computed::MaskBorderWidthValue>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::MaskBorderWidthValue &a, const css::computed::MaskBorderWidthValue &b) noexcept
  {
    return a.IsCalculated() || b.IsCalculated() || !a.HasSameType(b);
  }

  inline css::computed::MaskBorderWidthValue
    Blending<css::computed::MaskBorderWidthValue>::Blend(const css::computed::MaskBorderWidthValue &a,
                                                         const css::computed::MaskBorderWidthValue &b,
                                                         const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> css::computed::MaskBorderWidthValue
                          { return style::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> css::computed::MaskBorderWidthValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool Blending<css::computed::MaskBorderWidth>::CanBlend(const css::computed::MaskBorderWidth &a,
                                                          const css::computed::MaskBorderWidth &b) noexcept
  {
    return style::CanBlend(a.Values.Top(), b.Values.Top())
           && style::CanBlend(a.Values.Right(), b.Values.Right())
           && style::CanBlend(a.Values.Bottom(), b.Values.Bottom())
           && style::CanBlend(a.Values.Left(), b.Values.Left());
  }

  bool Blending<css::computed::MaskBorderWidth>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::MaskBorderWidth &a, const css::computed::MaskBorderWidth &b) noexcept
  {
    return style::RequiresInterpolationForAccumulativeIteration(a.Values.Top(), b.Values.Top())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Right(), b.Values.Right())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Bottom(), b.Values.Bottom())
           && style::RequiresInterpolationForAccumulativeIteration(a.Values.Left(), b.Values.Left());
  }

  css::computed::MaskBorderWidth
    Blending<css::computed::MaskBorderWidth>::Blend(const css::computed::MaskBorderWidth &a,
                                                    const css::computed::MaskBorderWidth &b,
                                                    const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return css::computed::MaskBorderWidth {
      style::Blend(a.Values.Top(), b.Values.Top(), context),
      style::Blend(a.Values.Right(), b.Values.Right(), context),
      style::Blend(a.Values.Bottom(), b.Values.Bottom(), context),
      style::Blend(a.Values.Left(), b.Values.Left(), context),
    };
  }
}

namespace krys::web::css
{
  computed::MaskBorderWidth
    ToComputed<computed::MaskBorderWidth>::operator()(const specified::BorderImageWidth &width,
                                                      const style::BuilderState &state) noexcept
  {
    auto convert = [&](const specified::BorderImageWidthValue &edge) -> computed::MaskBorderWidthValue
    {
      return krys::SwitchOn(
        edge, [](const keywords::Auto &keyword) -> computed::MaskBorderWidthValue { return keyword; },
        [&](const specified::LengthPercentage<NonNegative, float> &length) -> computed::MaskBorderWidthValue
        { return computed::MaskBorderWidthValue::LengthPercentage {ConvertToComputed(length, state)}; },
        [&](const specified::Number<NonNegative, float> &number) -> computed::MaskBorderWidthValue
        { return ConvertToComputed(number, state); });
    };
    return computed::MaskBorderWidth {convert(width.Values.Top()), convert(width.Values.Right()),
                                      convert(width.Values.Bottom()), convert(width.Values.Left())};
  }
}
