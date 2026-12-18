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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Borders/Computed/Shadow.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Generic/XAndY.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::computed
{
  struct SingleBoxShadow
  {
    computed::Color Color;
    SpaceSeparated<XAndY<computed::Length<All>>> Location;
    computed::Length<NonNegative> Blur;
    computed::Length<All> Spread;
    Maybe<keywords::Inset> Inset;

    KRYS_NODISCARD bool operator==(const SingleBoxShadow &) const noexcept = default;
  };

  using BoxShadowList = computed::ShadowList<SingleBoxShadow>;

  /// @see https://www.w3.org/TR/css-backgrounds-3/#propdef-box-shadow
  using BoxShadow = computed::Shadows<SingleBoxShadow>;

  // MARK: - Shadow-specific Interfaces

  KRYS_NODISCARD inline computed::ShadowStyle GetShadowStyle(const SingleBoxShadow &shadow) noexcept
  {
    return shadow.Inset.has_value() ? computed::ShadowStyle::Inset : computed::ShadowStyle::Normal;
  }

  KRYS_NODISCARD inline bool IsInset(const SingleBoxShadow &shadow) noexcept
  {
    return shadow.Inset.has_value();
  }

  KRYS_NODISCARD inline LayoutUnit PaintingSpread(const SingleBoxShadow &shadow,
                                                  const ZoomFactor &zoomFactor) noexcept
  {
    return LayoutUnit {shadow.Spread.ResolveZoom(zoomFactor)};
  }

  KRYS_NODISCARD inline BoxShadow InitialBoxShadow() noexcept
  {
    return keywords::None {};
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
                                                        const ComputationContext &) noexcept;
  };

  template <>
  struct ToComputed<computed::BoxShadow>
  {
    KRYS_NODISCARD computed::BoxShadow operator()(const specified::BoxShadow &,
                                                  const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::BoxShadowList>
  {
    void operator()(StringBuilder &, const computed::BoxShadowList &, const ComputedStyle &) noexcept;
  };

  template <>
  struct Blend<computed::SingleBoxShadow>
  {
    KRYS_NODISCARD computed::SingleBoxShadow operator()(const computed::SingleBoxShadow &,
                                                        const computed::SingleBoxShadow &,
                                                        const lerp::Context &) noexcept;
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
                                                  const lerp::Context &) noexcept;
  };

  template <>
  struct Shape<computed::SingleBoxShadow>
      : TupleShape<&computed::SingleBoxShadow::Color, &computed::SingleBoxShadow::Location,
                   &computed::SingleBoxShadow::Blur, &computed::SingleBoxShadow::Spread,
                   &computed::SingleBoxShadow::Inset>
  {
  };

  template <>
  struct Shape<computed::BoxShadow> : VariantShape
  {
  };
}
