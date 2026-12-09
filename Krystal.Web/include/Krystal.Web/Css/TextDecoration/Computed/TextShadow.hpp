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
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/TextDecoration/Specified/TextShadow.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"

namespace krys::web::css::computed
{
  struct SingleTextShadow
  {
    css::computed::Color Color;
    css::SpaceSeparated<css::XAndY<css::computed::Length<css::AllUnzoomed>>> Location;
    css::computed::Length<css::NonNegativeUnzoomed> Blur;

    KRYS_NODISCARD bool operator==(const SingleTextShadow &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const SingleTextShadow &value)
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
  using TextShadowList = css::computed::ShadowList<SingleTextShadow>;

  // <'text-shadow'> = none | <text-list>
  // https://www.w3.org/TR/css-text-decor-3/#propdef-text-shadow
  using TextShadow = css::computed::Shadows<SingleTextShadow>;

  // MARK: - Shadow-specific Interfaces

  KRYS_NODISCARD constexpr css::computed::ShadowStyle GetShadowStyle(const SingleTextShadow &) noexcept
  {
    return css::computed::ShadowStyle::Normal;
  }

  KRYS_NODISCARD constexpr bool IsInset(const SingleTextShadow &) noexcept
  {
    return false;
  }

  KRYS_NODISCARD constexpr LayoutUnit PaintingSpread(const SingleTextShadow &,
                                                     const css::ZoomFactor &) noexcept
  {
    return LayoutUnit();
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::SingleTextShadow> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::SingleTextShadow>
  {
    KRYS_NODISCARD computed::SingleTextShadow operator()(const specified::SingleTextShadow &,
                                                         const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct ToComputed<computed::TextShadow>
  {
    KRYS_NODISCARD computed::TextShadow operator()(const specified::TextShadow &,
                                                   const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct Serialise<computed::TextShadowList>
  {
    void operator()(StringBuilder &, const computed::TextShadowList &, const RenderStyle &) noexcept;
  };

  template <>
  struct Blend<computed::SingleTextShadow>
  {
    KRYS_NODISCARD computed::SingleTextShadow operator()(const computed::SingleTextShadow &,
                                                         const computed::SingleTextShadow &,
                                                         const css::lerp::Context &) noexcept;
  };

  template <>
  struct Blend<computed::TextShadow>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::TextShadow &, const computed::TextShadow &,
                                        const BlendingContext &) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const computed::TextShadow &,
                                                    const computed::TextShadow &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD computed::TextShadow operator()(const computed::TextShadow &, const computed::TextShadow &,
                                                   const css::lerp::Context &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::SingleTextShadow, 3)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::TextShadow)
