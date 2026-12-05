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

#pragma once

#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"

namespace krys::web::css::computed
{
  // <'line-height'> = normal | <number [0,∞]> | <length-percentage [0,∞]>
  // NOTE: <number [0,∞]> gets converted to <length-percentage [0,∞]>.
  // https://drafts.csswg.org/css-inline/#propdef-line-height
  struct LineHeight
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::NonNegativeUnzoomed>,
                                         css::keywords::Normal>
  {
    using Base::Base;

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return HoldsAlternative<css::keywords::Normal>();
    }

    KRYS_NODISCARD size_t ValueForHash() const noexcept
    {
      return SwitchOn(
        [&](const css::keywords::Normal &) -> size_t { return CombineFastHashes(0); },
        [&](const Fixed &fixed) -> size_t { return CombineFastHashes(1, fixed.UnresolvedValue()); },
        [&](const Percentage &percentage) -> size_t { return CombineFastHashes(2, percentage.Value); },
        [&](const Calc &) -> size_t { return CombineFastHashes(3); });
    }
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::LineHeight>
  {
    KRYS_NODISCARD css::computed::LineHeight operator()(BuilderState &, const css::Value &,
                                                        float multiplier = 1.0f) noexcept;

    KRYS_NODISCARD css::computed::LineHeight operator()(BuilderState &, const css::PrimitiveValue &,
                                                        float multiplier = 1.0f) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::LineHeight>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::LineHeight &,
                                        const css::computed::LineHeight &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::LineHeight &,
                                                    const css::computed::LineHeight &) noexcept;

    KRYS_NODISCARD static css::computed::LineHeight Blend(const css::computed::LineHeight &,
                                                          const css::computed::LineHeight &,
                                                          const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::LineHeight)
