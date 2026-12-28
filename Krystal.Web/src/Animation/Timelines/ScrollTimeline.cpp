/*
 * Copyright (C) 2023-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Animation/Timelines/ScrollTimeline.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimelinesController.hpp"
#include "Krystal.Web/Animation/WebAnimation.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollFunction.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRange.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Scrolling/ElementScroller.hpp"
#include "Krystal.Web/Page/Scrolling/ScrollTree.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayerScrollableArea.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include <algorithm>

namespace krys::web
{
  Ref<ScrollTimeline> ScrollTimeline::Create(web::Document &document,
                                             const ScrollTimelineOptions &options) noexcept
  {
    // https://drafts.csswg.org/scroll-animations-1/#dom-scrolltimeline-scrolltimeline

    // 1. Let timeline be the new ScrollTimeline object.
    auto timeline = AdoptRef(*new ScrollTimeline);

    // 2. Set the source of timeline to:
    if (auto optionalSource = options.Source)
    {
      // If the source member of options is present,
      // The source member of options.
      timeline->SetSource(optionalSource->get());
    }
    else if (RefPtr scrollingElement = document.ScrollingElementForAPI())
    {
      // Otherwise,
      // The scrollingElement of the Document associated with the Window that is the current global object.
      timeline->SetSource(scrollingElement.get());
    }

    // 3. Set the axis property of timeline to the corresponding value from options.
    timeline->SetAxis(options.Axis);

    if (RefPtr source = ShareRefPtr(timeline->_source.GetElement().get()))
    {
      (void)source->NodeDocument().UpdateLayoutIgnorePendingStylesheets();
      timeline->CacheCurrentTime();
    }

    return timeline;
  }

  Ref<ScrollTimeline> ScrollTimeline::Create(const CSSOMStringAtom &name, ScrollAxis axis) noexcept
  {
    return AdoptRef(*new ScrollTimeline(name, axis));
  }

  Ref<ScrollTimeline> ScrollTimeline::Create(css::computed::Scroller scroller, ScrollAxis axis) noexcept
  {
    return AdoptRef(*new ScrollTimeline(scroller, axis));
  }

  Ref<ScrollTimeline>
    ScrollTimeline::CreateInactiveStyleOriginatedTimeline(const CSSOMStringAtom &name) noexcept
  {
    auto timeline = AdoptRef(*new ScrollTimeline(name, ScrollAxis::Block));
    timeline->_isInactiveStyleOriginatedTimeline = true;
    return timeline;
  }

  // https://drafts.csswg.org/web-animations-2/#timelines
  // For a monotonic timeline, there is no upper bound on current time, and timeline duration is unresolved.
  // For a non-monotonic (e.g. scroll) timeline, the duration has a fixed upper bound. In this case, the
  // timeline is a progress-based timeline, and its timeline duration is 100%.
  ScrollTimeline::ScrollTimeline() noexcept : AnimationTimeline(WebAnimationTime::FromPercentage(100))
  {
  }

  ScrollTimeline::ScrollTimeline(const CSSOMStringAtom &name, ScrollAxis axis) noexcept : ScrollTimeline()
  {
    _axis = axis;
    _name = name;
  }

  ScrollTimeline::ScrollTimeline(css::computed::Scroller scroller, ScrollAxis axis) noexcept
      : ScrollTimeline()
  {
    _axis = axis;
    _scroller = scroller;
  }

  RefPtr<web::Element> ScrollTimeline::Source() const noexcept
  {
    return SourceIgnoringPendingStyle();
  }

  RefPtr<web::Element> ScrollTimeline::SourceIgnoringPendingStyle() const noexcept
  {
    auto source = _source.GetStyleable();
    if (!source)
    {
      return nullptr;
    }

    switch (_scroller)
    {
      case css::computed::Scroller::Nearest:
      {
        RefPtr nearestSource = ShareRefPtr(NearestLaidOutScroller(*source));
        if (auto *renderer = nearestSource ? nullptr : source->Renderer())
        {
          auto *container = renderer->EnclosingScrollableContainer();
          nearestSource = ShareRefPtr(container ? container->GetElement() : nullptr);
        }
        if (!nearestSource)
        {
          return nullptr;
        }
        Ref document = ShareRef(nearestSource->NodeDocument());
        RefPtr documentElement = document->DocumentElement();
        if (nearestSource.get() != documentElement.get())
        {
          return nearestSource;
        }
        // The viewport's scroller is the document element even in quirks mode, but the scrolling element in
        // that case is the <body> element, so we must make sure to return Document::ScrollingElement() unless
        // the document element was explicitly set as the source.
        return &source->Element == documentElement.get() ? nearestSource : document->ScrollingElement();
      }
      case css::computed::Scroller::Root: return source->Element.NodeDocument().ScrollingElement();
      case css::computed::Scroller::Self: return ShareRefPtr(&source->Element);
    }

    krys_unreachable();
  }

  void ScrollTimeline::SetSource(web::Element *source) noexcept
  {
    if (source)
    {
      SetSource(css::Styleable::FromElement(*source));
    }
    else
    {
      RemoveTimelineFromDocument(_source.GetElement().get());
      _source = css::WeakStyleable();
    }
  }

  void ScrollTimeline::SetSource(const css::Styleable &styleable) noexcept
  {
    if (_source == css::WeakStyleable(styleable))
    {
      return;
    }

    RefPtr previousSource = ShareRefPtr(_source.GetElement().get());
    _source = styleable;

    if (previousSource && &previousSource->NodeDocument() == &styleable.Element.NodeDocument())
    {
      return;
    }

    RemoveTimelineFromDocument(previousSource.get());

    styleable.Element.NodeDocument().EnsureTimelinesController().AddTimeline(*this);
  }

  void ScrollTimeline::RemoveTimelineFromDocument(web::Element *element) noexcept
  {
    if (element)
    {
      if (auto *timelinesController = element->NodeDocument().TimelinesController())
      {
        timelinesController->RemoveTimeline(*this);
      }
    }
  }

  AnimationTimelinesController *ScrollTimeline::Controller() const noexcept
  {
    if (auto styleable = _source.GetStyleable())
    {
      return &styleable->Element.NodeDocument().EnsureTimelinesController();
    }
    return nullptr;
  }

  ScrollTimeline::ResolvedScrollDirection ScrollTimeline::GetResolvedScrollDirection() const noexcept
  {
    auto writingMode = [&]() -> WritingMode
    {
      if (RefPtr source = SourceIgnoringPendingStyle())
      {
        if (auto *renderer = source->Renderer())
        {
          return renderer->Style().GetWritingMode();
        }
      }

      return {css::computed::InitialWritingMode(), css::computed::InitialDirection(),
              css::computed::InitialTextOrientation()};
    }();

    auto isVertical = [&]
    {
      switch (_axis)
      {
        case ScrollAxis::Block:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-scroll-block
          // Specifies to use the measure of progress along the block axis of the scroll container.
          // https://drafts.csswg.org/css-writing-modes-4/#block-axis
          // The axis in the block dimension, i.e. the vertical axis in horizontal writing modes and the
          // horizontal axis in vertical writing modes.
          return writingMode.IsHorizontal();
        case ScrollAxis::Inline:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-scroll-inline
          // Specifies to use the measure of progress along the inline axis of the scroll container.
          // https://drafts.csswg.org/css-writing-modes-4/#inline-axis
          // The axis in the inline dimension, i.e. the horizontal axis in horizontal writing modes and the
          // vertical axis in vertical writing modes.
          return writingMode.IsVertical();
        case ScrollAxis::X:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-scroll-x
          // Specifies to use the measure of progress along the horizontal axis of the scroll container.
          return false;
        case ScrollAxis::Y:
          // https://drafts.csswg.org/scroll-animations-1/#valdef-scroll-y
          // Specifies to use the measure of progress along the vertical axis of the scroll container.
          return true;
      }
      krys_unreachable();
    }();

    auto isReversed =
      (isVertical && !writingMode.IsAnyTopToBottom()) || (!isVertical && !writingMode.IsAnyLeftToRight());

    return {isVertical, isReversed};
  }

  auto ScrollTimeline::ComputeCurrentTimeData() const noexcept -> CurrentTimeData
  {
    RefPtr source = SourceIgnoringPendingStyle();
    if (!source)
    {
      return {};
    }
    auto *sourceScrollableArea = ScrollableAreaOf(*source);
    if (!sourceScrollableArea)
    {
      return {};
    }
    auto scrollDirection = GetResolvedScrollDirection();
    auto scrollOffset =
      static_cast<float>(scrollDirection.IsVertical ? sourceScrollableArea->GetScrollOffset().Y()
                                                    : sourceScrollableArea->GetScrollOffset().X());
    auto maxScrollOffset =
      static_cast<float>(scrollDirection.IsVertical ? sourceScrollableArea->MaximumScrollOffset().Y()
                                                    : sourceScrollableArea->MaximumScrollOffset().X());
    // Chrome appears to clip the current time of a scroll timeline in the [0-100] range. We match this
    // behavior for compatibility reasons, see https://github.com/w3c/csswg-drafts/issues/11033.
    if (maxScrollOffset > 0)
    {
      scrollOffset = std::clamp(scrollOffset, 0.f, maxScrollOffset);
    }
    return {scrollOffset, maxScrollOffset};
  }

  void ScrollTimeline::CacheCurrentTime() noexcept
  {
    auto previousMaxScrollOffset = _cachedCurrentTimeData.MaxScrollOffset;
    _cachedCurrentTimeData = ComputeCurrentTimeData();
    if (previousMaxScrollOffset != _cachedCurrentTimeData.MaxScrollOffset)
    {
      SourceMetricsDidChange();
    }
  }

  void ScrollTimeline::SourceMetricsDidChange() noexcept
  {
    for (const auto &animation : _animations)
    {
      animation->ProgressBasedTimelineSourceDidChangeMetrics();
    }
  }

  AnimationTimeline::ShouldUpdateAnimationsAndSendEvents
    ScrollTimeline::DocumentWillUpdateAnimationsAndSendEvents() noexcept
  {
    CacheCurrentTime();
    auto source = _source.GetStyleable();
    if (source && source->Element.IsConnected())
    {
      return ShouldUpdateAnimationsAndSendEvents::Yes;
    }
    return ShouldUpdateAnimationsAndSendEvents::No;
  }

  void ScrollTimeline::UpdateCurrentTimeIfStale() noexcept
  {
    // https://drafts.csswg.org/scroll-animations-1/#event-loop
    // We must update timelines that became stale in the process of updating the page rendering. This function
    // will be called during Page::UpdateRendering() after animations have been updated, requestAnimationFrame
    // callbacks have been serviced, styles have been updated and resize observers have been run.
    // See https://github.com/w3c/csswg-drafts/issues/12120 about clarifying this.
    auto source = _source.GetStyleable();
    if (!source || _animations.empty())
    {
      return;
    }

    auto previousMaxScrollOffset = _cachedCurrentTimeData.MaxScrollOffset;
    CacheCurrentTime();
    if (previousMaxScrollOffset == _cachedCurrentTimeData.MaxScrollOffset)
    {
      return;
    }

    bool needsStyleUpdate = false;
    for (const auto &animation : _animations)
    {
      if (RefPtr effect = ShareRefPtr(animation->GetKeyframeEffect()))
      {
        effect->Invalidate();
        needsStyleUpdate = true;
      }
    }

    if (needsStyleUpdate)
    {
      (void)source->Element.NodeDocument().UpdateStyleIfNeeded();
    }
  }

  void ScrollTimeline::SetTimelineScopeElement(const web::Element &element) noexcept
  {
    _timelineScopeElement = CreateWeakPtr(const_cast<web::Element *>(&element));
  }

  ScrollableArea *ScrollTimeline::ScrollableAreaOf(web::Element &source) noexcept
  {
    const auto *renderBox = source.GetRenderBox();
    if (!renderBox)
    {
      return nullptr;
    }

    auto &document = source.NodeDocument();
    auto *view = document.View();
    if (&source == document.ScrollingElement().get())
    {
      return view;
    }

    if (view && document.GetSettings().UsesBoxLayout)
    {
      // Until it's laid out again, what scrolled it goes on doing so.
      return view->Placement()           ? view->ScrollerOf(source)
             : source.ExistingScroller() ? &source.EnsureScroller()
                                         : nullptr;
    }
    return renderBox->HasLayer() ? renderBox->Layer()->GetScrollableArea() : nullptr;
  }

  web::Element *ScrollTimeline::GeneratingElementOf(const css::Styleable &styleable) noexcept
  {
    if (!styleable.PseudoElementIdentifier)
    {
      return &styleable.Element;
    }
    // FIXME: Markers and backdrops, which elements don't generate.
    switch (styleable.PseudoElementIdentifier->Type)
    {
      case css::PseudoElementType::Before: return styleable.Element.BeforePseudoElement();
      case css::PseudoElementType::After:  return styleable.Element.AfterPseudoElement();
      default:                             return nullptr;
    }
  }

  web::Element *ScrollTimeline::NearestLaidOutScroller(const css::Styleable &styleable) noexcept
  {
    auto *element = GeneratingElementOf(styleable);
    const auto *placement = element ? painting::PlacementOf(*element) : nullptr;
    auto fragments = placement ? placement->FragmentsOf(*element) : Span<const painting::PlacedFragment> {};
    if (fragments.empty())
    {
      return nullptr;
    }
    // What's placed may be placed again for the scroll containers, as layers have moved on by then.
    const auto &box = fragments.front().GeneratingBox();
    auto &document = element->NodeDocument();
    const auto *tree = document.View()->ScrollContainers();
    auto index = tree->IndexAround(box);
    return index ? tree->Nodes()[*index].ScrolledElement : document.DocumentElement().get();
  }

  css::computed::SingleAnimationRange ScrollTimeline::DefaultRange() const noexcept
  {
    return css::computed::SingleAnimationRange::DefaultForScrollTimeline();
  }

  ScrollTimeline::Data
    ScrollTimeline::ComputeTimelineData(UseCachedCurrentTime useCachedCurrentTime) const noexcept
  {
    auto currentTimeData =
      useCachedCurrentTime == UseCachedCurrentTime::Yes ? _cachedCurrentTimeData : ComputeCurrentTimeData();
    if (!currentTimeData.ScrollOffset && !currentTimeData.MaxScrollOffset)
    {
      return {};
    }
    return {currentTimeData.ScrollOffset, 0.f, currentTimeData.MaxScrollOffset};
  }

  Pair<WebAnimationTime, WebAnimationTime> ScrollTimeline::IntervalForAttachmentRange(
    const css::computed::SingleAnimationRange &attachmentRange) const noexcept
  {
    auto maxScrollOffset = _cachedCurrentTimeData.MaxScrollOffset;
    if (!maxScrollOffset)
    {
      return {WebAnimationTime::FromPercentage(0), WebAnimationTime::FromPercentage(100)};
    }

    auto attachmentRangeOrDefault = attachmentRange.IsDefault() ? DefaultRange() : attachmentRange;

    // The offsets are used at the source's zoom.
    auto zoom = css::ZoomFactor {1.0f, 1.0f};
    if (RefPtr source = SourceIgnoringPendingStyle(); source && source->Renderer())
    {
      zoom = source->Renderer()->Style().UsedZoomForLength();
    }

    auto computedPercentageIfNecessary =
      [&](const css::computed::SingleAnimationRangeLength &rangeOffset) -> double
    {
      if (auto percentage = rangeOffset.TryPercentage())
      {
        return percentage->Value;
      }
      return css::ToUsed<float>(rangeOffset, maxScrollOffset, zoom) / maxScrollOffset * 100;
    };

    return {WebAnimationTime::FromPercentage(
              computedPercentageIfNecessary(attachmentRangeOrDefault.Start.GetOffset())),
            WebAnimationTime::FromPercentage(
              computedPercentageIfNecessary(attachmentRangeOrDefault.End.GetOffset()))};
  }

  Maybe<WebAnimationTime> ScrollTimeline::CurrentTime(UseCachedCurrentTime useCachedCurrentTime) noexcept
  {
    // https://drafts.csswg.org/scroll-animations-1/#scroll-timeline-progress
    // Progress (the current time) for a scroll progress timeline is calculated as:
    // scroll offset ÷ (scrollable overflow size − scroll container size)
    auto data = ComputeTimelineData(useCachedCurrentTime);
    auto range = data.RangeEnd - data.RangeStart;
    if (!range)
    {
      return null;
    }

    auto scrollDirection = GetResolvedScrollDirection();
    auto distance =
      scrollDirection.IsReversed ? data.RangeEnd - data.ScrollOffset : data.ScrollOffset - data.RangeStart;
    auto progress = distance / range;
    return WebAnimationTime::FromPercentage(progress * 100);
  }

  void ScrollTimeline::AnimationTimingDidChange(WebAnimation &animation) noexcept
  {
    AnimationTimeline::AnimationTimingDidChange(animation);

    auto source = _source.GetStyleable();
    if (!source || !animation.PendingIgnoringPendingStyle() || animation.IsEffectInvalidationSuspended())
    {
      return;
    }

    if (auto *frame = source->Element.NodeDocument().Frame())
    {
      frame->ScheduleRenderingUpdate(RenderingUpdateStep::Animations);
    }
  }
}
