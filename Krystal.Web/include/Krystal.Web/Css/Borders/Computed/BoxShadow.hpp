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
#include "Krystal.Web/Css/Borders/Computed/Shadow.hpp"
#include "Krystal.Web/Css/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::computed
{
  struct SingleBoxShadow
  {
    css::computed::Color Color;
    css::SpaceSeparated<css::XAndY<css::computed::Length<css::AllUnzoomed>>> Location;
    css::computed::Length<css::NonNegativeUnzoomed> Blur;
    css::computed::Length<css::AllUnzoomed> Spread;
    Maybe<css::keywords::Inset> Inset;

    KRYS_NODISCARD bool operator==(const SingleBoxShadow &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const SingleBoxShadow &value)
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
  using BoxShadowList = css::computed::ShadowList<SingleBoxShadow>;

  // <'box-shadow'> = none | <box-shadow-list>
  // https://www.w3.org/TR/css-backgrounds-3/#propdef-box-shadow
  using BoxShadow = css::computed::Shadows<SingleBoxShadow>;

  // MARK: - Shadow-specific Interfaces

  KRYS_NODISCARD inline css::computed::ShadowStyle GetShadowStyle(const SingleBoxShadow &shadow) noexcept
  {
    return shadow.Inset.has_value() ? css::computed::ShadowStyle::Inset : css::computed::ShadowStyle::Normal;
  }

  KRYS_NODISCARD inline bool IsInset(const SingleBoxShadow &shadow) noexcept
  {
    return shadow.Inset.has_value();
  }

  KRYS_NODISCARD inline LayoutUnit PaintingSpread(const SingleBoxShadow &shadow,
                                                  const css::ZoomFactor &zoomFactor) noexcept
  {
    return LayoutUnit {shadow.Spread.ResolveZoom(zoomFactor)};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::SingleBoxShadow> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::SingleBoxShadow>
  {
    KRYS_NODISCARD computed::SingleBoxShadow operator()(const specified::SingleBoxShadow &,
                                                        const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct ToComputed<computed::BoxShadow>
  {
    KRYS_NODISCARD computed::BoxShadow operator()(const specified::BoxShadow &,
                                                  const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct Serialise<computed::BoxShadowList>
  {
    void operator()(StringBuilder &, const computed::BoxShadowList &, const RenderStyle &) noexcept;
  };

  template <>
  struct Blend<computed::SingleBoxShadow>
  {
    KRYS_NODISCARD computed::SingleBoxShadow operator()(const computed::SingleBoxShadow &,
                                                        const computed::SingleBoxShadow &,
                                                        const css::lerp::Context &) noexcept;
  };

  template <>
  struct Blend<computed::BoxShadow>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BoxShadow &, const computed::BoxShadow &,
                                        const BlendingContext &) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const computed::BoxShadow &,
                                                    const computed::BoxShadow &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD computed::BoxShadow operator()(const computed::BoxShadow &, const computed::BoxShadow &,
                                                  const css::lerp::Context &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::SingleBoxShadow, 5)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BoxShadow)
