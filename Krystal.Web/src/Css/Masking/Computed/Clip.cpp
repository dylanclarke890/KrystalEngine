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

#include "Krystal.Web/Css/Masking/Computed/Clip.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  template <>
  struct traits::Blend<computed::ClipEdge>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ClipEdge &, const computed::ClipEdge &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::ClipEdge &,
                                                    const computed::ClipEdge &) noexcept;

    KRYS_NODISCARD computed::ClipEdge operator()(const computed::ClipEdge &, const computed::ClipEdge &,
                                                 const BlendingContext &) noexcept;
  };

  template <>
  struct traits::Blend<computed::ClipRect>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ClipRect &, const computed::ClipRect &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::ClipRect &,
                                                    const computed::ClipRect &) noexcept;

    KRYS_NODISCARD computed::ClipRect operator()(const computed::ClipRect &, const computed::ClipRect &,
                                                 const BlendingContext &) noexcept;
  };

  computed::Clip traits::ToComputed<computed::Clip>::operator()(const specified::Clip &value,
                                                                const style::BuilderState &state) noexcept
  {
    auto convertEdge = [&](const specified::ClipEdge &edge) -> computed::ClipEdge
    {
      return krys::SwitchOn(
        edge, [](const keywords::Auto &keyword) -> computed::ClipEdge { return keyword; },
        [&](const specified::Length<> &length) -> computed::ClipEdge
        { return css::ToComputed(length, state); });
    };

    return krys::SwitchOn(
      value.Value, [](const keywords::Auto &keyword) -> computed::Clip { return keyword; },
      [&](const specified::ClipRect &rect) -> computed::Clip
      {
        return computed::ClipRect {convertEdge((*rect)->Top()), convertEdge((*rect)->Right()),
                                   convertEdge((*rect)->Bottom()), convertEdge((*rect)->Left())};
      });
  }

  bool traits::Blend<computed::ClipEdge>::CanBlend(const computed::ClipEdge &a,
                                                   const computed::ClipEdge &b) noexcept
  {
    return a.IsAuto() == b.IsAuto();
  }

  bool traits::Blend<computed::ClipEdge>::RequiresInterpolationForAccumulativeIteration(
    const computed::ClipEdge &a, const computed::ClipEdge &b) noexcept
  {
    return a.IsAuto() != b.IsAuto();
  }

  computed::ClipEdge traits::Blend<computed::ClipEdge>::operator()(const computed::ClipEdge &a,
                                                                   const computed::ClipEdge &b,
                                                                   const BlendingContext &context) noexcept
  {
    if (a.IsAuto() || b.IsAuto())
    {
      return context.Progress < 0.5 ? a : b;
    }

    krys_debug_assert(CanBlend(a, b));
    return css::Blend(*a.TryValue(), *b.TryValue(), context);
  }

  bool traits::Blend<computed::ClipRect>::CanBlend(const computed::ClipRect &a,
                                                   const computed::ClipRect &b) noexcept
  {
    return css::CanBlend(*a.Value, *b.Value);
  }

  bool traits::Blend<computed::ClipRect>::RequiresInterpolationForAccumulativeIteration(
    const computed::ClipRect &a, const computed::ClipRect &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(*a.Value, *b.Value);
  }

  computed::ClipRect traits::Blend<computed::ClipRect>::operator()(const computed::ClipRect &a,
                                                                   const computed::ClipRect &b,
                                                                   const BlendingContext &context) noexcept
  {
    auto edges = css::Blend(*a.Value, *b.Value, context);
    return computed::ClipRect {edges->Top(), edges->Right(), edges->Bottom(), edges->Left()};
  }

  bool traits::Blend<computed::Clip>::CanBlend(const computed::Clip &a, const computed::Clip &b) noexcept
  {
    return !a.IsAuto() && !b.IsAuto() && css::CanBlend(*a._value, *b._value);
  }

  bool traits::Blend<computed::Clip>::RequiresInterpolationForAccumulativeIteration(
    const computed::Clip &a, const computed::Clip &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(
      a._value.value_or(computed::ClipRect {keywords::Auto {}}),
      b._value.value_or(computed::ClipRect {keywords::Auto {}}));
  }

  computed::Clip traits::Blend<computed::Clip>::operator()(const computed::Clip &a, const computed::Clip &b,
                                                           const BlendingContext &context) noexcept
  {
    return css::Blend(a._value.value_or(computed::ClipRect {keywords::Auto {}}),
                      b._value.value_or(computed::ClipRect {keywords::Auto {}}), context);
  }
}
