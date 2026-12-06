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

#include "Krystal.Web/Css/Modules/Masking/Computed/Clip.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Masking/Specified/Clip.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueCreation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::Clip CSSValueConversion<css::computed::Clip>::operator()(BuilderState &state,
                                                                          const css::Value &value) noexcept
  {
    auto convertEdge = [&](const css::specified::ClipEdge &edge) -> css::computed::ClipEdge
    {
      return krys::SwitchOn(
        edge, [](const css::keywords::Auto &keyword) -> css::computed::ClipEdge { return keyword; },
        [&](const css::specified::Length<> &length) -> css::computed::ClipEdge
        { return ConvertToStyle(length, state); });
    };

    return krys::SwitchOn(
      Downcast<css::TypedValue<css::specified::Clip>>(value).Get().Value,
      [](const css::keywords::Auto &keyword) -> css::computed::Clip { return keyword; },
      [&](const css::specified::ClipRect &rect) -> css::computed::Clip
      {
        return css::computed::ClipRect {convertEdge(rect->Top()), convertEdge(rect->Right()),
                                        convertEdge(rect->Bottom()), convertEdge(rect->Left())};
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::Clip>::operator()(css::ValuePool &,
                                                                    const RenderStyle &style,
                                                                    const css::computed::Clip &value) noexcept
  {
    using TypedClip = css::TypedValue<css::specified::Clip>;
    auto convertEdge = [&](const css::computed::ClipEdge &edge) -> css::specified::ClipEdge
    {
      if (auto length = edge.TryLength())
      {
        return ConvertToCSS(*length, style);
      }
      return css::keywords::Auto {};
    };

    return value.SwitchOn([](const css::keywords::Auto &keyword) -> Ref<css::Value>
                          { return TypedClip::Create(css::specified::Clip {keyword}); },
                          [&](const css::computed::ClipRect &rect) -> Ref<css::Value>
                          {
                            return TypedClip::Create(css::specified::Clip {css::specified::ClipRect {
                              css::CommaSeparatedRectEdges<css::specified::ClipEdge> {
                                convertEdge(rect.Value->Top()), convertEdge(rect.Value->Right()),
                                convertEdge(rect.Value->Bottom()), convertEdge(rect.Value->Left())}}});
                          });
  }

  // MARK: - Blending
  template <>
  struct Blending<css::computed::ClipEdge>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::ClipEdge &,
                                        const css::computed::ClipEdge &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::ClipEdge &,
                                                    const css::computed::ClipEdge &) noexcept;

    KRYS_NODISCARD css::computed::ClipEdge Blend(const css::computed::ClipEdge &,
                                                 const css::computed::ClipEdge &,
                                                 const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::ClipRect>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::ClipRect &,
                                        const css::computed::ClipRect &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::ClipRect &,
                                                    const css::computed::ClipRect &) noexcept;

    KRYS_NODISCARD static css::computed::ClipRect Blend(const css::computed::ClipRect &,
                                                        const css::computed::ClipRect &,
                                                        const BlendingContext &) noexcept;
  };

  bool Blending<css::computed::ClipEdge>::CanBlend(const css::computed::ClipEdge &a,
                                                   const css::computed::ClipEdge &b) noexcept
  {
    return a.IsAuto() == b.IsAuto();
  }

  bool Blending<css::computed::ClipEdge>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::ClipEdge &a, const css::computed::ClipEdge &b) noexcept
  {
    return a.IsAuto() != b.IsAuto();
  }

  css::computed::ClipEdge Blending<css::computed::ClipEdge>::Blend(const css::computed::ClipEdge &a,
                                                                   const css::computed::ClipEdge &b,
                                                                   const BlendingContext &context) noexcept
  {
    if (a.IsAuto() || b.IsAuto())
    {
      return context.Progress < 0.5 ? a : b;
    }

    krys_debug_assert(CanBlend(a, b));
    return style::Blend(*a.TryValue(), *b.TryValue(), context);
  }

  bool Blending<css::computed::ClipRect>::CanBlend(const css::computed::ClipRect &a,
                                                   const css::computed::ClipRect &b) noexcept
  {
    return style::CanBlend(a.Value->Top(), b.Value->Top())
           && style::CanBlend(a.Value->Right(), b.Value->Right())
           && style::CanBlend(a.Value->Bottom(), b.Value->Bottom())
           && style::CanBlend(a.Value->Left(), b.Value->Left());
  }

  bool Blending<css::computed::ClipRect>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::ClipRect &a, const css::computed::ClipRect &b) noexcept
  {
    return style::RequiresInterpolationForAccumulativeIteration(a.Value->Top(), b.Value->Top())
           && style::RequiresInterpolationForAccumulativeIteration(a.Value->Right(), b.Value->Right())
           && style::RequiresInterpolationForAccumulativeIteration(a.Value->Bottom(), b.Value->Bottom())
           && style::RequiresInterpolationForAccumulativeIteration(a.Value->Left(), b.Value->Left());
  }

  css::computed::ClipRect Blending<css::computed::ClipRect>::Blend(const css::computed::ClipRect &a,
                                                                   const css::computed::ClipRect &b,
                                                                   const BlendingContext &context) noexcept
  {
    return css::computed::ClipRect {
      style::Blend(a.Value->Top(), b.Value->Top(), context),
      style::Blend(a.Value->Right(), b.Value->Right(), context),
      style::Blend(a.Value->Bottom(), b.Value->Bottom(), context),
      style::Blend(a.Value->Left(), b.Value->Left(), context),
    };
  }

  bool Blending<css::computed::Clip>::CanBlend(const css::computed::Clip &a,
                                               const css::computed::Clip &b) noexcept
  {
    return !a.IsAuto() && !b.IsAuto() && style::CanBlend(*a._value, *b._value);
  }

  bool Blending<css::computed::Clip>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::Clip &a, const css::computed::Clip &b) noexcept
  {
    return style::RequiresInterpolationForAccumulativeIteration(
      a._value.value_or(css::computed::ClipRect {css::keywords::Auto {}}),
      b._value.value_or(css::computed::ClipRect {css::keywords::Auto {}}));
  }

  css::computed::Clip Blending<css::computed::Clip>::Blend(const css::computed::Clip &a,
                                                           const css::computed::Clip &b,
                                                           const BlendingContext &context) noexcept
  {
    return style::Blend(a._value.value_or(css::computed::ClipRect {css::keywords::Auto {}}),
                        b._value.value_or(css::computed::ClipRect {css::keywords::Auto {}}), context);
  }
}
