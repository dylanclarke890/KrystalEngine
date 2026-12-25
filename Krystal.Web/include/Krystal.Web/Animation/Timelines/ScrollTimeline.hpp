/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollAxis.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollTimelineOptions.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollFunction.hpp"

namespace krys::web
{
  class Document;
  class Element;
  class RenderElement;
  class ScrollableArea;

  /// @brief A timeline whose progress is the scroll position of a scroll container, as a percentage.
  /// @see https://drafts.csswg.org/scroll-animations-1/#scrolltimeline-interface
  // FIXME: Accelerated representations, once there are threaded animations.
  class ScrollTimeline : public AnimationTimeline
  {
  public:
    struct ResolvedScrollDirection
    {
      bool IsVertical;
      bool IsReversed;
    };

  protected:
    struct Data
    {
      float ScrollOffset {0};
      float RangeStart {0};
      float RangeEnd {0};
    };

  private:
    struct CurrentTimeData
    {
      float ScrollOffset {0};
      float MaxScrollOffset {0};
    };

    css::WeakStyleable _source;
    ScrollAxis _axis {ScrollAxis::Block};
    CSSOMStringAtom _name {null};
    css::computed::Scroller _scroller {css::computed::Scroller::Self};
    WeakPtr<web::Element> _timelineScopeElement;
    CurrentTimeData _cachedCurrentTimeData {};
    bool _isInactiveStyleOriginatedTimeline {false};

  public:
    /// @see https://drafts.csswg.org/scroll-animations-1/#dom-scrolltimeline-scrolltimeline
    KRYS_NODISCARD static Ref<ScrollTimeline> Create(web::Document &document,
                                                     const ScrollTimelineOptions &options = {}) noexcept;

    KRYS_NODISCARD static Ref<ScrollTimeline> Create(const CSSOMStringAtom &name, ScrollAxis axis) noexcept;

    KRYS_NODISCARD static Ref<ScrollTimeline> Create(css::computed::Scroller scroller,
                                                     ScrollAxis axis) noexcept;

    KRYS_NODISCARD static Ref<ScrollTimeline>
      CreateInactiveStyleOriginatedTimeline(const CSSOMStringAtom &name) noexcept;

    KRYS_NODISCARD const css::WeakStyleable &SourceStyleable() const noexcept
    {
      return _source;
    }

    /// @see https://drafts.csswg.org/scroll-animations-1/#dom-scrolltimeline-source
    KRYS_NODISCARD virtual RefPtr<web::Element> Source() const noexcept;

    KRYS_NODISCARD virtual RefPtr<web::Element> SourceIgnoringPendingStyle() const noexcept;

    void SetSource(web::Element *source) noexcept;

    void SetSource(const css::Styleable &styleable) noexcept;

    KRYS_NODISCARD ScrollAxis Axis() const noexcept
    {
      return _axis;
    }

    void SetAxis(ScrollAxis axis) noexcept
    {
      _axis = axis;
    }

    KRYS_NODISCARD const CSSOMStringAtom &GetName() const noexcept
    {
      return _name;
    }

    void SetName(const CSSOMStringAtom &name) noexcept
    {
      _name = name;
    }

    KRYS_NODISCARD bool IsInactiveStyleOriginatedTimeline() const noexcept
    {
      return _isInactiveStyleOriginatedTimeline;
    }

    KRYS_NODISCARD ShouldUpdateAnimationsAndSendEvents
      DocumentWillUpdateAnimationsAndSendEvents() noexcept override;

    void UpdateCurrentTimeIfStale() noexcept;

    KRYS_NODISCARD AnimationTimelinesController *Controller() const noexcept override;

    KRYS_NODISCARD Maybe<WebAnimationTime>
      CurrentTime(UseCachedCurrentTime useCachedCurrentTime = UseCachedCurrentTime::Yes) noexcept override;

    KRYS_NODISCARD css::computed::SingleAnimationRange DefaultRange() const noexcept override;

    KRYS_NODISCARD const WeakPtr<web::Element> &TimelineScopeDeclaredElement() const noexcept
    {
      return _timelineScopeElement;
    }

    void SetTimelineScopeElement(const web::Element &element) noexcept;

    void ClearTimelineScopeDeclaredElement() noexcept
    {
      _timelineScopeElement = nullptr;
    }

    /// @brief The start and end of @p attachmentRange, as times (percentages) of this timeline.
    KRYS_NODISCARD virtual Pair<WebAnimationTime, WebAnimationTime>
      IntervalForAttachmentRange(const css::computed::SingleAnimationRange &attachmentRange) const noexcept;

    void RemoveTimelineFromDocument(web::Element *element) noexcept;

  protected:
    ScrollTimeline(const CSSOMStringAtom &name, ScrollAxis axis) noexcept;

    KRYS_NODISCARD virtual Data ComputeTimelineData(
      UseCachedCurrentTime useCachedCurrentTime = UseCachedCurrentTime::Yes) const noexcept;

    /// @brief What scrolls @p source's box, or the view if that's what @p source scrolls. It's null if
    /// neither does.
    KRYS_NODISCARD static ScrollableArea *ScrollableAreaOf(web::Element &source) noexcept;

    /// @brief The element that generates @p styleable's box, or null if it's not an element or its
    /// `::before` or `::after`.
    KRYS_NODISCARD static web::Element *GeneratingElementOf(const css::Styleable &styleable) noexcept;

    /// @brief The element whose box is the nearest scroll container around @p styleable's in the box layout,
    /// or the document element if that's the viewport. It's null if the box layout isn't in use or is out of
    /// date.
    KRYS_NODISCARD static web::Element *NearestLaidOutScroller(const css::Styleable &styleable) noexcept;

    KRYS_NODISCARD ResolvedScrollDirection GetResolvedScrollDirection() const noexcept;

    void SourceMetricsDidChange() noexcept;

  private:
    ScrollTimeline() noexcept;

    ScrollTimeline(css::computed::Scroller scroller, ScrollAxis axis) noexcept;

    KRYS_NODISCARD bool IsScrollTimeline() const noexcept final
    {
      return true;
    }

    void AnimationTimingDidChange(WebAnimation &animation) noexcept override;

    KRYS_NODISCARD CurrentTimeData ComputeCurrentTimeData() const noexcept;

    void CacheCurrentTime() noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_ANIMATION_TIMELINE(krys::web::ScrollTimeline, IsScrollTimeline())
