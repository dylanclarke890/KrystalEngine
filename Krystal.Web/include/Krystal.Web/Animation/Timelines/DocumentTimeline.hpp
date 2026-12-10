/*
 * Copyright (C) 2017 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Time/Timer.hpp"
#include "Krystal.Web/Animation/Timelines/AnimationTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimelineOptions.hpp"

namespace krys::web::css
{
  class CSSTransition;
}

namespace krys::web
{
  class AnimationEventBase;
  class Document;

  using AnimationEvents = List<Ref<AnimationEventBase>>;

  /// @brief The default timeline of a document: its time is the host's time since the document's time origin.
  /// @see https://drafts.csswg.org/web-animations-1/#the-documents-default-timeline
  // FIXME: Accelerated timelines (threaded animations), once there are any.
  class DocumentTimeline final : public AnimationTimeline
  {
  private:
    Timer _tickScheduleTimer;
    AnimationEvents _pendingAnimationEvents;
    HashSet<RefPtr<WebAnimation>> _acceleratedAnimationsPendingRunningStateChange;
    WeakPtr<web::Document> _document;
    Seconds _originTime;
    bool _animationResolutionScheduled {false};
    bool _shouldScheduleAnimationResolutionForNewPendingEvents {true};

    DocumentTimeline(web::Document &document, Seconds originTime) noexcept;

  public:
    ~DocumentTimeline() noexcept override;

    KRYS_NODISCARD static Ref<DocumentTimeline> Create(web::Document &document) noexcept;

    /// @brief The `DocumentTimeline(options)` constructor: a timeline whose zero time is the options' origin
    /// time.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-documenttimeline-documenttimeline
    KRYS_NODISCARD static Ref<DocumentTimeline> Create(web::Document &document,
                                                       DocumentTimelineOptions options) noexcept;

    KRYS_NODISCARD web::Document *Document() const noexcept
    {
      return _document.get();
    }

    KRYS_NODISCARD Maybe<WebAnimationTime>
      CurrentTime(UseCachedCurrentTime useCachedCurrentTime = UseCachedCurrentTime::Yes) noexcept override;

    void AnimationTimingDidChange(WebAnimation &animation) noexcept override;

    void RemoveAnimation(WebAnimation &animation) noexcept override;

    void TransitionDidComplete(Ref<css::CSSTransition> &&transition) noexcept;

    void AnimationAcceleratedRunningStateDidChange(WebAnimation &animation) noexcept;

    void DetachFromDocument() noexcept override;

    void EnqueueAnimationEvent(AnimationEventBase &event) noexcept;

    KRYS_NODISCARD bool HasPendingAnimationEventForAnimation(const WebAnimation &animation) const noexcept;

    KRYS_NODISCARD ShouldUpdateAnimationsAndSendEvents
      DocumentWillUpdateAnimationsAndSendEvents() noexcept override;

    /// @see https://drafts.csswg.org/web-animations/#removing-replaced-animations
    void RemoveReplacedAnimations() noexcept;

    KRYS_NODISCARD AnimationEvents PrepareForPendingAnimationEventsDispatch() noexcept;

    void DocumentDidUpdateAnimationsAndSendEvents() noexcept;

    void StyleOriginatedAnimationsWereCreated() noexcept;

    void PendingStartTimeWasSetOnAnimation() noexcept;

    /// @brief The interval between the document's rendering updates.
    KRYS_NODISCARD Seconds AnimationInterval() const noexcept;

    void SuspendAnimations() noexcept override;

    void ResumeAnimations() noexcept override;

    /// @see https://drafts.csswg.org/web-animations-1/#ref-for-timeline-time-to-origin-relative-time
    KRYS_NODISCARD Seconds ConvertTimelineTimeToOriginRelativeTime(Seconds timelineTime) const noexcept;

  private:
    KRYS_NODISCARD bool IsDocumentTimeline() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD AnimationTimelinesController *Controller() const noexcept override;

    void ScheduleAnimationResolution() noexcept;

    void ClearTickScheduleTimer() noexcept;

    void ScheduleNextTick() noexcept;

    void ApplyPendingAcceleratedAnimations() noexcept;

    KRYS_NODISCARD bool AnimationCanBeRemoved(WebAnimation &animation) noexcept;

    KRYS_NODISCARD bool ShouldRunUpdateAnimationsAndSendEventsIgnoringSuspensionState() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_ANIMATION_TIMELINE(krys::web::DocumentTimeline, IsDocumentTimeline())
