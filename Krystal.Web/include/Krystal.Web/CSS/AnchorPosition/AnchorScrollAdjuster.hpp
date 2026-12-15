/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class RenderBox;
  class RenderBoxModelObject;
  class RenderView;

  /// @brief A scroller's scroll position, or the viewport's (without a scroller), when an anchor-positioned
  /// box was laid out.
  struct AnchorScrollSnapshot
  {
    WeakPtr<const RenderBox> Scroller;
    LayoutPoint ScrollSnapshot;

    AnchorScrollSnapshot(const RenderBox &scroller, LayoutPoint snapshot) noexcept;

    explicit AnchorScrollSnapshot(LayoutPoint snapshot) noexcept;

    KRYS_NODISCARD LayoutSize AdjustmentForCurrentScrollPosition() const noexcept;

    KRYS_NODISCARD bool operator==(const AnchorScrollSnapshot &) const noexcept;
  };

  /// @brief Shifts an anchor-positioned box by how far the scrollers between it and its default anchor have
  /// scrolled since it was laid out: its default scroll shift.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#scroll
  class AnchorScrollAdjuster
  {
  public:
    enum class Diff : uint8
    {
      New,
      SnapshotsDiffer,
      SnapshotsMatch,
    };

  private:
    CheckedRef<RenderBox> _anchored;
    List<AnchorScrollSnapshot> _scrollSnapshots;
    bool _needsXAdjustment : 1 {false};
    bool _needsYAdjustment : 1 {false};
    bool _adjustForViewport : 1 {false};
    bool _hasChainedAnchor : 1 {false};
    bool _hasStickyAnchor : 1 {false};
    bool _isHidden : 1 {false};
    bool _hasFallback : 1 {false};
    LayoutSize _stickySnapshot;
    LayoutSizeLimits _fallbackLimits;

  public:
    AnchorScrollAdjuster(RenderBox &anchored, const RenderBoxModelObject &defaultAnchor) noexcept;

    AnchorScrollAdjuster(const AnchorScrollAdjuster &) noexcept;

    AnchorScrollAdjuster(AnchorScrollAdjuster &&) noexcept;

    ~AnchorScrollAdjuster() noexcept;

    AnchorScrollAdjuster &operator=(const AnchorScrollAdjuster &) noexcept;

    AnchorScrollAdjuster &operator=(AnchorScrollAdjuster &&) noexcept;

    KRYS_NODISCARD RenderBox *Anchored() const noexcept;

    KRYS_NODISCARD bool IsEmpty() const noexcept;

    KRYS_NODISCARD bool MayNeedAdjustment() const noexcept
    {
      return _needsXAdjustment || _needsYAdjustment;
    }

    KRYS_NODISCARD bool MayNeedXAdjustment() const noexcept
    {
      return _needsXAdjustment;
    }

    KRYS_NODISCARD bool MayNeedYAdjustment() const noexcept
    {
      return _needsYAdjustment;
    }

    KRYS_NODISCARD bool IsHidden() const noexcept
    {
      return _isHidden;
    }

    void SetHidden(bool hide) noexcept
    {
      _isHidden = hide;
    }

    void AddSnapshot(const RenderBox &scroller) noexcept;

    void AddViewportSnapshot(const RenderView &) noexcept;

    KRYS_NODISCARD bool HasViewportSnapshot() const noexcept
    {
      return _adjustForViewport;
    }

    // Snapshot differences can require invalidation.
    KRYS_NODISCARD bool RecaptureDiffers(const AnchorScrollAdjuster &) const noexcept;

    void SetFallbackLimits(const RenderBox &anchored) noexcept;

    KRYS_NODISCARD bool HasFallbackLimits() const noexcept
    {
      return _hasFallback;
    }

    KRYS_NODISCARD bool ExceedsFallbackLimits(LayoutSize adjustment) const noexcept
    {
      return !_fallbackLimits.Fits(adjustment);
    }

    KRYS_NODISCARD LayoutSize AccumulateAdjustments(const RenderView &,
                                                    const RenderBox &anchored) const noexcept;

    bool InvalidateForScroller(const RenderBox &scroller) noexcept;

  private:
    KRYS_NODISCARD LayoutSize AdjustmentForViewport(const RenderView &) const noexcept;
  };
}

namespace krys::web::css
{
  /// @brief Records the scroll positions that @p anchored's default scroll shift is measured from, after it's
  /// laid out.
  void CaptureScrollSnapshots(RenderBox &anchored,
                              bool invalidateStyleForScrollPositionChanges = true) noexcept;

  /// @brief Shifts the anchor-positioned boxes in @p renderView by how far their scrollers have scrolled.
  void UpdateScrollAdjustments(RenderView &renderView) noexcept;
}
