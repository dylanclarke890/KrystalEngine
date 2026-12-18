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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Inline/Specified/LineHeight.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"

namespace krys::web::css::computed
{
  // NOTE: <number [0,∞]> gets converted to <length-percentage [0,∞]>.
  /// @see https://drafts.csswg.org/css-inline/#propdef-line-height
  struct LineHeight : computed::LengthPercentageOrKeyword<NonNegative, keywords::Normal>
  {
    using Base::Base;

    KRYS_NODISCARD bool IsNormal() const noexcept
    {
      return HoldsAlternative<keywords::Normal>();
    }

    KRYS_NODISCARD size_t ValueForHash() const noexcept
    {
      return SwitchOn(
        [&](const keywords::Normal &) -> size_t { return CombineFastHashes(0); },
        [&](const Fixed &fixed) -> size_t { return CombineFastHashes(1, fixed.UnresolvedValue()); },
        [&](const Percentage &percentage) -> size_t { return CombineFastHashes(2, percentage.Value); },
        [&](const Calc &) -> size_t { return CombineFastHashes(3); });
    }
  };

  KRYS_NODISCARD inline LineHeight InitialLineHeight() noexcept
  {
    return keywords::Normal {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::LineHeight>
  {
    KRYS_NODISCARD computed::LineHeight operator()(const specified::LineHeight &,
                                                   const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::LineHeight>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::LineHeight &, const computed::LineHeight &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::LineHeight &,
                                                    const computed::LineHeight &) noexcept;

    KRYS_NODISCARD computed::LineHeight operator()(const computed::LineHeight &, const computed::LineHeight &,
                                                   const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::LineHeight> : VariantShape
  {
  };
}
