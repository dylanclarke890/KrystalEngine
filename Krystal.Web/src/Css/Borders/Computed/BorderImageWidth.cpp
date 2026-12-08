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
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::BorderImageWidth
    ToComputed<computed::BorderImageWidth>::operator()(const specified::BorderImageWidth &width,
                                                       const style::BuilderState &state) noexcept
  {
    auto convert = [&](const specified::BorderImageWidthValue &edge) -> computed::BorderImageWidthValue
    {
      return krys::SwitchOn(
        edge, [](const keywords::Auto &keyword) -> computed::BorderImageWidthValue { return keyword; },
        [&](const specified::LengthPercentage<NonNegative, float> &length) -> computed::BorderImageWidthValue
        { return computed::BorderImageWidthValue::LengthPercentage {ConvertToComputed(length, state)}; },
        [&](const specified::Number<NonNegative, float> &number) -> computed::BorderImageWidthValue
        { return ConvertToComputed(number, state); });
    };
    return computed::BorderImageWidth {convert(width.Values.Top()), convert(width.Values.Right()),
                                       convert(width.Values.Bottom()), convert(width.Values.Left())};
  }

  inline bool
    Blending<computed::BorderImageWidthValue>::CanBlend(const computed::BorderImageWidthValue &a,
                                                        const computed::BorderImageWidthValue &b) noexcept
  {
    if (a.HasSameType(b))
    {
      return true;
    }

    return (a.IsLengthPercentage() || a.IsNumber()) && (b.IsLengthPercentage() || b.IsNumber())
           && a.IsNumber() == b.IsNumber();
  }

  inline bool Blending<computed::BorderImageWidthValue>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageWidthValue &a, const computed::BorderImageWidthValue &b) noexcept
  {
    return a.IsCalculated() || b.IsCalculated() || !a.HasSameType(b);
  }

  inline computed::BorderImageWidthValue
    Blending<computed::BorderImageWidthValue>::Blend(const computed::BorderImageWidthValue &a,
                                                     const computed::BorderImageWidthValue &b,
                                                     const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return std::visit(
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> computed::BorderImageWidthValue
                          { return css::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> computed::BorderImageWidthValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool Blending<computed::BorderImageWidth>::CanBlend(const computed::BorderImageWidth &a,
                                                      const computed::BorderImageWidth &b) noexcept
  {
    return css::CanBlend(a.Values.Top(), b.Values.Top()) && css::CanBlend(a.Values.Right(), b.Values.Right())
           && css::CanBlend(a.Values.Bottom(), b.Values.Bottom())
           && css::CanBlend(a.Values.Left(), b.Values.Left());
  }

  bool Blending<computed::BorderImageWidth>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageWidth &a, const computed::BorderImageWidth &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Values.Top(), b.Values.Top())
           && css::RequiresInterpolationForAccumulativeIteration(a.Values.Right(), b.Values.Right())
           && css::RequiresInterpolationForAccumulativeIteration(a.Values.Bottom(), b.Values.Bottom())
           && css::RequiresInterpolationForAccumulativeIteration(a.Values.Left(), b.Values.Left());
  }

  computed::BorderImageWidth
    Blending<computed::BorderImageWidth>::Blend(const computed::BorderImageWidth &a,
                                                const computed::BorderImageWidth &b,
                                                const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return computed::BorderImageWidth {
      css::Blend(a.Values.Top(), b.Values.Top(), context),
      css::Blend(a.Values.Right(), b.Values.Right(), context),
      css::Blend(a.Values.Bottom(), b.Values.Bottom(), context),
      css::Blend(a.Values.Left(), b.Values.Left(), context),
    };
  }
}
