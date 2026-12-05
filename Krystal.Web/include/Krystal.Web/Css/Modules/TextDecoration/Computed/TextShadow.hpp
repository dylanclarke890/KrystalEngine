/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Borders/Shadow.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadow.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"

namespace krys::web::css::computed
{
  struct TextShadow
  {
    css::computed::Color Color;
    css::SpaceSeparatedPoint<css::computed::Length<css::AllUnzoomed>> Location;
    css::computed::Length<css::NonNegativeUnzoomed> Blur;

    KRYS_NODISCARD bool operator==(const TextShadow &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const TextShadow &value)
  {
    if constexpr (!I)
    {
      return value.Color;
    }
    else if constexpr (I == 1)
    {
      return value.Location;
    }
    else if constexpr (I == 2)
    {
      return value.Blur;
    }
  }

  // <text-shadow-list> = <single-text-shadow>#
  using TextShadowList = style::ShadowList<TextShadow>;

  // <'text-shadow'> = none | <text-list>
  // https://www.w3.org/TR/css-text-decor-3/#propdef-text-shadow
  using TextShadows = style::Shadows<TextShadow>;

  // MARK: - Shadow-specific Interfaces

  KRYS_NODISCARD constexpr style::ShadowStyle GetShadowStyle(const TextShadow &) noexcept
  {
    return style::ShadowStyle::Normal;
  }

  KRYS_NODISCARD constexpr bool IsInset(const TextShadow &) noexcept
  {
    return false;
  }

  KRYS_NODISCARD constexpr LayoutUnit PaintingSpread(const TextShadow &, const style::ZoomFactor &) noexcept
  {
    return LayoutUnit();
  }
}

namespace krys::web::style
{
  // MARK: - Conversions

  template <>
  struct ToCSS<css::computed::TextShadow>
  {
    KRYS_NODISCARD css::specified::TextShadow operator()(const css::computed::TextShadow &,
                                                         const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::TextShadow>
  {
    KRYS_NODISCARD css::computed::TextShadow operator()(const css::specified::TextShadow &,
                                                        const BuilderState &) noexcept;
  };

  // `TextShadowList` is special-cased to return a `css::TextShadowPropertyValue`.
  template <>
  struct CSSValueCreation<css::computed::TextShadowList>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::TextShadowList &) noexcept;
  };

  template <>
  struct CSSValueConversion<css::computed::TextShadows>
  {
    KRYS_NODISCARD css::computed::TextShadows operator()(BuilderState &, const css::Value &) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::TextShadowList>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::TextShadowList &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::TextShadow>
  {
    KRYS_NODISCARD static css::computed::TextShadow Blend(const css::computed::TextShadow &,
                                                          const css::computed::TextShadow &,
                                                          const RenderStyle &, const RenderStyle &,
                                                          const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::TextShadows>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::TextShadows &,
                                        const css::computed::TextShadows &, CompositeOperation) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::TextShadows &,
                                                    const css::computed::TextShadows &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD static css::computed::TextShadows Blend(const css::computed::TextShadows &,
                                                           const css::computed::TextShadows &,
                                                           const RenderStyle &, const RenderStyle &,
                                                           const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::TextShadow, 3)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::TextShadows)
