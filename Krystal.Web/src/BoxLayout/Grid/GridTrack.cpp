/*
 * Copyright (C) 2017 Igalia S.L.
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/BoxLayout/Grid/GridTrack.hpp"

namespace krys::web
{
  LayoutUnit GridTrack::BaseSize() const noexcept
  {
    krys_debug_assert(IsGrowthLimitBiggerThanBaseSize());
    return std::max(_baseSize, 0_lu);
  }

  LayoutUnit GridTrack::UnclampedBaseSize() const noexcept
  {
    krys_debug_assert(IsGrowthLimitBiggerThanBaseSize());
    return _baseSize;
  }

  const LayoutUnit &GridTrack::GrowthLimit() const noexcept
  {
    krys_debug_assert(IsGrowthLimitBiggerThanBaseSize());
    krys_debug_assert(!_growthLimitCap || _growthLimitCap.value() >= _growthLimit
                      || BaseSize() >= _growthLimitCap.value());
    return _growthLimit;
  }

  void GridTrack::SetBaseSize(LayoutUnit baseSize) noexcept
  {
    _baseSize = baseSize;
    EnsureGrowthLimitIsBiggerThanBaseSize();
  }

  void GridTrack::SetGrowthLimit(LayoutUnit growthLimit) noexcept
  {
    _growthLimit =
      growthLimit == infinity ? growthLimit : std::min(growthLimit, _growthLimitCap.value_or(growthLimit));
    EnsureGrowthLimitIsBiggerThanBaseSize();
  }

  LayoutUnit GridTrack::GrowthLimitIfNotInfinite() const noexcept
  {
    krys_debug_assert(IsGrowthLimitBiggerThanBaseSize());
    return _growthLimit == infinity ? BaseSize() : _growthLimit;
  }

  void GridTrack::SetTempSize(const LayoutUnit &tempSize) noexcept
  {
    krys_debug_assert(tempSize >= 0);
    krys_debug_assert(GrowthLimitIsInfinite() || GrowthLimit() >= tempSize);
    _tempSize = tempSize;
  }

  void GridTrack::GrowTempSize(const LayoutUnit &tempSize) noexcept
  {
    krys_debug_assert(tempSize >= 0);
    _tempSize += tempSize;
  }

  void GridTrack::SetGrowthLimitCap(Maybe<LayoutUnit> growthLimitCap) noexcept
  {
    krys_debug_assert(!growthLimitCap || growthLimitCap.value() >= 0);
    _growthLimitCap = growthLimitCap;
  }

  const css::computed::GridTrackSize &GridTrack::CachedTrackSize() const noexcept
  {
    krys_assert(_cachedTrackSize);
    return *_cachedTrackSize;
  }

  void GridTrack::SetCachedTrackSize(const css::computed::GridTrackSize &cachedTrackSize) noexcept
  {
    _cachedTrackSize = cachedTrackSize;
  }

  void GridTrack::EnsureGrowthLimitIsBiggerThanBaseSize() noexcept
  {
    if (_growthLimit != infinity && _growthLimit < std::max(_baseSize, 0_lu))
    {
      _growthLimit = std::max(_baseSize, 0_lu);
    }
  }
}
