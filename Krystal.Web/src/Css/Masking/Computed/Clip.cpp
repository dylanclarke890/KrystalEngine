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
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  template <>
  struct Blending<computed::ClipEdge>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ClipEdge &, const computed::ClipEdge &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::ClipEdge &,
                                                    const computed::ClipEdge &) noexcept;

    KRYS_NODISCARD computed::ClipEdge Blend(const computed::ClipEdge &, const computed::ClipEdge &,
                                            const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<computed::ClipRect>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ClipRect &, const computed::ClipRect &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::ClipRect &,
                                                    const computed::ClipRect &) noexcept;

    KRYS_NODISCARD static computed::ClipRect Blend(const computed::ClipRect &, const computed::ClipRect &,
                                                   const BlendingContext &) noexcept;
  };

  computed::Clip ToComputed<computed::Clip>::operator()(const specified::Clip &value,
                                                        const style::BuilderState &state) noexcept
  {
    auto convertEdge = [&](const specified::ClipEdge &edge) -> computed::ClipEdge
    {
      return krys::SwitchOn(
        edge, [](const keywords::Auto &keyword) -> computed::ClipEdge { return keyword; },
        [&](const specified::Length<> &length) -> computed::ClipEdge
        { return ConvertToComputed(length, state); });
    };

    return krys::SwitchOn(
      value.Value, [](const keywords::Auto &keyword) -> computed::Clip { return keyword; },
      [&](const specified::ClipRect &rect) -> computed::Clip
      {
        return computed::ClipRect {convertEdge(rect->Top()), convertEdge(rect->Right()),
                                   convertEdge(rect->Bottom()), convertEdge(rect->Left())};
      });
  }

  bool Blending<computed::ClipEdge>::CanBlend(const computed::ClipEdge &a,
                                              const computed::ClipEdge &b) noexcept
  {
    return a.IsAuto() == b.IsAuto();
  }

  bool Blending<computed::ClipEdge>::RequiresInterpolationForAccumulativeIteration(
    const computed::ClipEdge &a, const computed::ClipEdge &b) noexcept
  {
    return a.IsAuto() != b.IsAuto();
  }

  computed::ClipEdge Blending<computed::ClipEdge>::Blend(const computed::ClipEdge &a,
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

  bool Blending<computed::ClipRect>::CanBlend(const computed::ClipRect &a,
                                              const computed::ClipRect &b) noexcept
  {
    return css::CanBlend(a.Value->Top(), b.Value->Top()) && css::CanBlend(a.Value->Right(), b.Value->Right())
           && css::CanBlend(a.Value->Bottom(), b.Value->Bottom())
           && css::CanBlend(a.Value->Left(), b.Value->Left());
  }

  bool Blending<computed::ClipRect>::RequiresInterpolationForAccumulativeIteration(
    const computed::ClipRect &a, const computed::ClipRect &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(a.Value->Top(), b.Value->Top())
           && css::RequiresInterpolationForAccumulativeIteration(a.Value->Right(), b.Value->Right())
           && css::RequiresInterpolationForAccumulativeIteration(a.Value->Bottom(), b.Value->Bottom())
           && css::RequiresInterpolationForAccumulativeIteration(a.Value->Left(), b.Value->Left());
  }

  computed::ClipRect Blending<computed::ClipRect>::Blend(const computed::ClipRect &a,
                                                         const computed::ClipRect &b,
                                                         const BlendingContext &context) noexcept
  {
    return computed::ClipRect {
      css::Blend(a.Value->Top(), b.Value->Top(), context),
      css::Blend(a.Value->Right(), b.Value->Right(), context),
      css::Blend(a.Value->Bottom(), b.Value->Bottom(), context),
      css::Blend(a.Value->Left(), b.Value->Left(), context),
    };
  }

  bool Blending<computed::Clip>::CanBlend(const computed::Clip &a, const computed::Clip &b) noexcept
  {
    return !a.IsAuto() && !b.IsAuto() && css::CanBlend(*a._value, *b._value);
  }

  bool
    Blending<computed::Clip>::RequiresInterpolationForAccumulativeIteration(const computed::Clip &a,
                                                                            const computed::Clip &b) noexcept
  {
    return css::RequiresInterpolationForAccumulativeIteration(
      a._value.value_or(computed::ClipRect {keywords::Auto {}}),
      b._value.value_or(computed::ClipRect {keywords::Auto {}}));
  }

  computed::Clip Blending<computed::Clip>::Blend(const computed::Clip &a, const computed::Clip &b,
                                                 const BlendingContext &context) noexcept
  {
    return css::Blend(a._value.value_or(computed::ClipRect {keywords::Auto {}}),
                      b._value.value_or(computed::ClipRect {keywords::Auto {}}), context);
  }
}
