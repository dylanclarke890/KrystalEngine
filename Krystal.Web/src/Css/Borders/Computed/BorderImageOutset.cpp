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

#include "Krystal.Web/Css/Borders/Computed/BorderImageOutset.hpp"

#include "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  computed::BorderImageOutset
    ToComputed<computed::BorderImageOutset>::operator()(const specified::BorderImageOutset &outset,
                                                        const style::BuilderState &state) noexcept
  {
    auto convert = [&](const specified::BorderImageOutsetValue &edge) -> computed::BorderImageOutsetValue
    {
      return krys::SwitchOn(edge, [&](const auto &numeric) -> computed::BorderImageOutsetValue
                            { return ConvertToComputed(numeric, state); });
    };
    return computed::BorderImageOutset {convert(outset.Values.Top()), convert(outset.Values.Right()),
                                        convert(outset.Values.Bottom()), convert(outset.Values.Left())};
  }

  inline bool
    Blending<computed::BorderImageOutsetValue>::CanBlend(const computed::BorderImageOutsetValue &a,
                                                         const computed::BorderImageOutsetValue &b) noexcept
  {
    return a.HasSameType(b);
  }

  inline bool Blending<computed::BorderImageOutsetValue>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageOutsetValue &a, const computed::BorderImageOutsetValue &b) noexcept
  {
    return !a.HasSameType(b);
  }

  inline computed::BorderImageOutsetValue
    Blending<computed::BorderImageOutsetValue>::Blend(const computed::BorderImageOutsetValue &a,
                                                      const computed::BorderImageOutsetValue &b,
                                                      const BlendingContext &context) noexcept
  {
    if (!a.HasSameType(b))
    {
      return computed::BorderImageOutsetValue {0_css_px};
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
      krys::CreateVisitor([&]<typename T>(const T &a, const T &b) -> computed::BorderImageOutsetValue
                          { return css::Blend(a, b, context); },
                          [&](const auto &, const auto &) -> computed::BorderImageOutsetValue
                          { krys_unreachable(); }),
      a._value, b._value);
  }

  bool Blending<computed::BorderImageOutset>::CanBlend(const computed::BorderImageOutset &a,
                                                       const computed::BorderImageOutset &b) noexcept
  {
    return css::CanBlend(a.Values.Top(), b.Values.Top()) && css::CanBlend(a.Values.Right(), b.Values.Right())
           && css::CanBlend(a.Values.Bottom(), b.Values.Bottom())
           && css::CanBlend(a.Values.Left(), b.Values.Left());
  }

  bool Blending<computed::BorderImageOutset>::RequiresInterpolationForAccumulativeIteration(
    const computed::BorderImageOutset &a, const computed::BorderImageOutset &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Values.Top(), b.Values.Top())
           && css::RequiresInterpolationForAccumulativeIteration(a.Values.Right(), b.Values.Right())
           && css::RequiresInterpolationForAccumulativeIteration(a.Values.Bottom(), b.Values.Bottom())
           && css::RequiresInterpolationForAccumulativeIteration(a.Values.Left(), b.Values.Left());
  }

  computed::BorderImageOutset
    Blending<computed::BorderImageOutset>::Blend(const computed::BorderImageOutset &a,
                                                 const computed::BorderImageOutset &b,
                                                 const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    return computed::BorderImageOutset {
      css::Blend(a.Values.Top(), b.Values.Top(), context),
      css::Blend(a.Values.Right(), b.Values.Right(), context),
      css::Blend(a.Values.Bottom(), b.Values.Bottom(), context),
      css::Blend(a.Values.Left(), b.Values.Left(), context),
    };
  }
}
