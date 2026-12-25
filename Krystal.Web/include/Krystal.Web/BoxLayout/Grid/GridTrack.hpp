/*
 * Copyright (C) 2017 Igalia S.L.
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTrackSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include <algorithm>

namespace krys::web
{
  constexpr inline int infinity = -1;

  /// @brief A grid track being sized: its base size, growth limit and the sizes the algorithm plans for it.
  class GridTrack final
  {
  private:
    LayoutUnit _baseSize {0};
    LayoutUnit _growthLimit {0};
    LayoutUnit _plannedSize {0};
    LayoutUnit _tempSize {0};
    Maybe<LayoutUnit> _growthLimitCap;
    bool _infinitelyGrowable {false};
    Maybe<css::computed::GridTrackSize> _cachedTrackSize;

  public:
    GridTrack() noexcept = default;

    KRYS_NODISCARD LayoutUnit BaseSize() const noexcept;

    KRYS_NODISCARD LayoutUnit UnclampedBaseSize() const noexcept;

    void SetBaseSize(LayoutUnit baseSize) noexcept;

    KRYS_NODISCARD const LayoutUnit &GrowthLimit() const noexcept;

    KRYS_NODISCARD bool GrowthLimitIsInfinite() const noexcept
    {
      return _growthLimit == infinity;
    }

    void SetGrowthLimit(LayoutUnit growthLimit) noexcept;

    KRYS_NODISCARD bool InfiniteGrowthPotential() const noexcept
    {
      return GrowthLimitIsInfinite() || _infinitelyGrowable;
    }

    KRYS_NODISCARD LayoutUnit GrowthLimitIfNotInfinite() const noexcept;

    KRYS_NODISCARD const LayoutUnit &PlannedSize() const noexcept
    {
      return _plannedSize;
    }

    void SetPlannedSize(LayoutUnit plannedSize) noexcept
    {
      _plannedSize = plannedSize;
    }

    KRYS_NODISCARD const LayoutUnit &TempSize() const noexcept
    {
      return _tempSize;
    }

    void SetTempSize(const LayoutUnit &tempSize) noexcept;

    void GrowTempSize(const LayoutUnit &tempSize) noexcept;

    KRYS_NODISCARD bool InfinitelyGrowable() const noexcept
    {
      return _infinitelyGrowable;
    }

    void SetInfinitelyGrowable(bool infinitelyGrowable) noexcept
    {
      _infinitelyGrowable = infinitelyGrowable;
    }

    void SetGrowthLimitCap(Maybe<LayoutUnit> growthLimitCap) noexcept;

    KRYS_NODISCARD Maybe<LayoutUnit> GrowthLimitCap() const noexcept
    {
      return _growthLimitCap;
    }

    KRYS_NODISCARD const css::computed::GridTrackSize &CachedTrackSize() const noexcept;

    void SetCachedTrackSize(const css::computed::GridTrackSize &cachedTrackSize) noexcept;

  private:
    KRYS_NODISCARD bool IsGrowthLimitBiggerThanBaseSize() const noexcept
    {
      return GrowthLimitIsInfinite() || _growthLimit >= std::max(_baseSize, 0_lu);
    }

    void EnsureGrowthLimitIsBiggerThanBaseSize() noexcept;
  };
}
