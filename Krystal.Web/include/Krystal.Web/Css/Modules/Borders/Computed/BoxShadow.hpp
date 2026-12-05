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
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumeric.hpp"

namespace krys::web::css::computed
{
  struct BoxShadow
  {
    css::computed::Color Color;
    css::SpaceSeparatedPoint<css::computed::Length<css::AllUnzoomed>> Location;
    css::computed::Length<css::NonNegativeUnzoomed> Blur;
    css::computed::Length<css::AllUnzoomed> Spread;
    Maybe<css::keywords::Inset> Inset;

    KRYS_NODISCARD bool operator==(const BoxShadow &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const BoxShadow &value)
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
    else if constexpr (I == 3)
    {
      return value.Spread;
    }
    else if constexpr (I == 4)
    {
      return value.Inset;
    }
  }

  // <box-shadow-list> = <single-box-shadow>#
  using BoxShadowList = style::ShadowList<BoxShadow>;

  // <'box-shadow'> = none | <box-shadow-list>
  // https://www.w3.org/TR/css-backgrounds-3/#propdef-box-shadow
  using BoxShadows = style::Shadows<BoxShadow>;

  // MARK: - Shadow-specific Interfaces

  KRYS_NODISCARD inline style::ShadowStyle GetShadowStyle(const BoxShadow &shadow) noexcept
  {
    return shadow.Inset.has_value() ? style::ShadowStyle::Inset : style::ShadowStyle::Normal;
  }

  KRYS_NODISCARD inline bool IsInset(const BoxShadow &shadow) noexcept
  {
    return shadow.Inset.has_value();
  }

  KRYS_NODISCARD inline LayoutUnit PaintingSpread(const BoxShadow &shadow,
                                                  const style::ZoomFactor &zoomFactor) noexcept
  {
    return LayoutUnit {shadow.Spread.ResolveZoom(zoomFactor)};
  }
}

namespace krys::web::style
{
  // MARK: - Conversions

  template <>
  struct ToCSS<css::computed::BoxShadow>
  {
    KRYS_NODISCARD css::specified::BoxShadow operator()(const css::computed::BoxShadow &,
                                                        const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::BoxShadow>
  {
    KRYS_NODISCARD css::computed::BoxShadow operator()(const css::specified::BoxShadow &,
                                                       const BuilderState &) noexcept;
  };

  // `BoxShadowList` is special-cased to return a `css::BoxShadowPropertyValue`.
  template <>
  struct CSSValueCreation<css::computed::BoxShadowList>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::BoxShadowList &) noexcept;
  };

  template <>
  struct CSSValueConversion<css::computed::BoxShadows>
  {
    KRYS_NODISCARD css::computed::BoxShadows operator()(BuilderState &, const css::Value &) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::BoxShadowList>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::BoxShadowList &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::BoxShadow>
  {
    KRYS_NODISCARD static css::computed::BoxShadow Blend(const css::computed::BoxShadow &,
                                                         const css::computed::BoxShadow &,
                                                         const RenderStyle &, const RenderStyle &,
                                                         const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::BoxShadows>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::BoxShadows &, const css::computed::BoxShadows &,
                                        CompositeOperation) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::BoxShadows &,
                                                    const css::computed::BoxShadows &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD static css::computed::BoxShadows Blend(const css::computed::BoxShadows &,
                                                          const css::computed::BoxShadows &,
                                                          const RenderStyle &, const RenderStyle &,
                                                          const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::BoxShadow, 5)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BoxShadows)
