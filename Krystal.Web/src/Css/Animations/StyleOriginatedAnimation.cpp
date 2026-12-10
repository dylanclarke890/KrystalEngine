/*
 * Copyright (C) 2018-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Animations/StyleOriginatedAnimation.hpp"
#include "Krystal.Web/Animation/AnimationEffect.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimeline.hpp"
#include "Krystal.Web/Animation/WebAnimationUtilities.hpp"
#include "Krystal.Web/Css/Animations/StyleOriginatedAnimationEvent.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Dom/Events/EventNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"

namespace krys::web::css
{
  StyleOriginatedAnimation::StyleOriginatedAnimation(const css::Styleable &styleable) noexcept
      : WebAnimation(styleable.Element.NodeDocument()), _owningElement(CreateWeakPtr(&styleable.Element)),
        _owningPseudoElementIdentifier(styleable.PseudoElementIdentifier)
  {
  }

  StyleOriginatedAnimation::~StyleOriginatedAnimation() noexcept = default;

  Maybe<css::Styleable> StyleOriginatedAnimation::OwningElement() const noexcept
  {
    if (_owningElement)
    {
      return css::Styleable(*_owningElement, _owningPseudoElementIdentifier);
    }
    return null;
  }

  void StyleOriginatedAnimation::Tick() noexcept
  {
    bool wasRelevant = IsRelevant();

    WebAnimation::Tick();
    InvalidateDOMEvents();

    // If a style-originated animation transitions from a non-idle state to an idle state, it means it was
    // canceled using the Web Animations API and it should be disassociated from its owner element. From this
    // point on, this animation is like any other animation and should not appear in the maps containing
    // running CSS Transitions and CSS Animations for a given element.
    if (wasRelevant && PlayStateIgnoringPendingStyle() == WebAnimation::PlayState::Idle)
    {
      DisassociateFromOwningElement();
    }
  }

  bool StyleOriginatedAnimation::CanHaveGlobalPosition() noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animation-composite-order
    // https://drafts.csswg.org/css-transitions-2/#animation-composite-order
    // CSS Animations and CSS Transitions generated using the markup defined in this specification are not
    // added to the global animation list when they are created. Instead, these animations are appended to the
    // global animation list at the first moment when they transition out of the idle play state after being
    // disassociated from their owning element.
    return !_owningElement && PlayStateIgnoringPendingStyle() != WebAnimation::PlayState::Idle;
  }

  void StyleOriginatedAnimation::DisassociateFromOwningElement() noexcept
  {
    if (!_owningElement)
    {
      return;
    }

    OwningElement()->RemoveStyleOriginatedAnimationFromListsForOwningElement(*this);
    _owningElement = nullptr;
  }

  void StyleOriginatedAnimation::Initialize(const RenderStyle *oldStyle, const RenderStyle &newStyle,
                                            const css::StyleResolutionContext &resolutionContext) noexcept
  {
    WebAnimation::Initialize();

    // We need to suspend invalidation of the animation's keyframe effect during its creation as it would
    // otherwise trigger invalidation of the document's style and this would be incorrect since it would
    // happen during style invalidation.
    SuspendEffectInvalidation();

    krys_debug_assert(_owningElement);

    Ref effect = KeyframeEffect::Create(*_owningElement, _owningPseudoElementIdentifier);
    SetEffectWithoutOverridingStyle(effect);
    SetTimelineWithoutOverridingStyle(
      ShareRefPtr<AnimationTimeline>(&_owningElement->NodeDocument().Timeline()));
    effect->ComputeStyleOriginatedAnimationBlendingKeyframes(oldStyle, newStyle, resolutionContext);
    SyncPropertiesWithBackingAnimation();
    if (BackingAnimationPlayState() == css::computed::AnimationPlayState::Running)
    {
      (void)PlayWithoutOverridingStyle();
    }
    else
    {
      (void)PauseWithoutOverridingStyle();
    }

    UnsuspendEffectInvalidation();
  }

  void StyleOriginatedAnimation::SyncPropertiesWithBackingAnimation() noexcept
  {
  }

  Maybe<WebAnimationTime> StyleOriginatedAnimation::StartTime() const noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::StartTime();
  }

  Maybe<WebAnimationTime> StyleOriginatedAnimation::CurrentTime() const noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::CurrentTime();
  }

  WebAnimation::PlayState StyleOriginatedAnimation::GetPlayState() const noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::GetPlayState();
  }

  WebAnimation::ReplaceState StyleOriginatedAnimation::GetReplaceState() const noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::GetReplaceState();
  }

  bool StyleOriginatedAnimation::Pending() const noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::Pending();
  }

  Promise<void> &StyleOriginatedAnimation::Ready() noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::Ready();
  }

  Promise<void> &StyleOriginatedAnimation::Finished() noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::Finished();
  }

  ExceptionOr<void> StyleOriginatedAnimation::Play() noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::Play();
  }

  ExceptionOr<void> StyleOriginatedAnimation::Pause() noexcept
  {
    FlushPendingStyleChanges();
    return WebAnimation::Pause();
  }

  void StyleOriginatedAnimation::FlushPendingStyleChanges() const noexcept
  {
    if (RefPtr keyframeEffect = ShareRefPtr(GetKeyframeEffect()))
    {
      if (RefPtr target = ShareRefPtr(keyframeEffect->Target()))
      {
        (void)target->NodeDocument().UpdateStyleIfNeeded();
      }
    }
  }

  void StyleOriginatedAnimation::SetTimelineWithoutOverridingStyle(
    RefPtr<AnimationTimeline> newTimeline) noexcept
  {
    if (TimelineIgnoringPendingStyle() && !newTimeline)
    {
      auto cancelationTime = ComputeCancelationTime();
      Ref protectedThis = ShareRef(*this);
      WebAnimation::SetTimelineWithoutOverridingStyle(nullptr);
      InvalidateDOMEvents(cancelationTime);
    }
    else
    {
      WebAnimation::SetTimelineWithoutOverridingStyle(krys::move(newTimeline));
    }
  }

  void StyleOriginatedAnimation::Cancel(WebAnimation::Silently silently) noexcept
  {
    auto cancelationTime = ComputeCancelationTime();

    Ref protectedThis = ShareRef(*this);
    WebAnimation::Cancel(silently);

    if (!_owningElement)
    {
      return;
    }

    auto isPending = PendingIgnoringPendingStyle();
    if (isPending && _wasPending)
    {
      return;
    }

    bool wasIdle = _previousPhase == AnimationEffectPhase::Idle;
    bool wasAfter = _previousPhase == AnimationEffectPhase::After;

    if (!wasIdle && !wasAfter)
    {
      if (IsCSSAnimation())
      {
        EnqueueDOMEvent(event_names::AnimationCancel, cancelationTime, cancelationTime);
      }
      else if (IsCSSTransition())
      {
        EnqueueDOMEvent(event_names::TransitionCancel, cancelationTime, cancelationTime);
      }
    }

    _wasPending = isPending;
    _previousPhase = AnimationEffectPhase::Idle;
    _previousIteration = 0;
  }

  void StyleOriginatedAnimation::CancelFromStyle(WebAnimation::Silently silently) noexcept
  {
    Cancel(silently);
    DisassociateFromOwningElement();
  }

  AnimationEffectPhase StyleOriginatedAnimation::PhaseWithoutEffect() const noexcept
  {
    // This shouldn't be called if we actually have an effect.
    krys_debug_assert(!Effect());

    auto animationCurrentTime = CurrentTimeIgnoringPendingStyle();
    if (!animationCurrentTime)
    {
      return AnimationEffectPhase::Idle;
    }

    // Since we don't have an effect, the duration will be zero so the phase is 'before' if the current time
    // is less than zero.
    return *animationCurrentTime < animationCurrentTime->MatchingZero() ? AnimationEffectPhase::Before
                                                                        : AnimationEffectPhase::After;
  }

  WebAnimationTime StyleOriginatedAnimation::EffectTimeAtStart() const noexcept
  {
    if (RefPtr effect = ShareRefPtr(Effect()))
    {
      return effect->Delay();
    }
    return Seconds {0};
  }

  WebAnimationTime StyleOriginatedAnimation::EffectTimeAtIteration(double iteration) const noexcept
  {
    if (RefPtr effect = ShareRefPtr(Effect()))
    {
      auto iterationDuration = effect->IterationDuration();
      // We need not account for delay with progress-based animations as the Web Animations spec does not
      // specify how to account for them.
      if (iterationDuration.Percentage())
      {
        return iterationDuration * iteration;
      }
      return effect->Delay() + iterationDuration * iteration;
    }
    return Seconds {0};
  }

  WebAnimationTime StyleOriginatedAnimation::EffectTimeAtEnd() const noexcept
  {
    if (RefPtr effect = ShareRefPtr(Effect()))
    {
      return effect->EndTime();
    }
    return Seconds {0};
  }

  WebAnimationTime StyleOriginatedAnimation::ComputeCancelationTime() const noexcept
  {
    if (_owningElement)
    {
      if (RefPtr animationEffect = ShareRefPtr(Effect()))
      {
        if (auto activeTime = animationEffect->GetBasicTiming().ActiveTime)
        {
          return *activeTime;
        }
      }
    }
    return Seconds {0};
  }

  void StyleOriginatedAnimation::InvalidateDOMEvents(WebAnimationTime cancelationTime) noexcept
  {
    if (!_owningElement)
    {
      return;
    }

    auto isPending = PendingIgnoringPendingStyle();
    if (isPending && _wasPending)
    {
      return;
    }

    double iteration = 0;
    AnimationEffectPhase currentPhase;
    WebAnimationTime intervalStart;
    WebAnimationTime intervalEnd;

    RefPtr animationEffect = ShareRefPtr(Effect());
    if (animationEffect)
    {
      auto timing = animationEffect->GetComputedTimingIgnoringPendingStyle();
      if (auto computedIteration = timing.CurrentIteration)
      {
        iteration = *computedIteration;
      }
      currentPhase = timing.Phase;
      if (timing.ActiveDuration.Percentage())
      {
        // We need not account for delay with progress-based animations as the Web Animations spec does not
        // specify how to account for them.
        auto zero = timing.ActiveDuration.MatchingZero();
        intervalStart = std::max(zero, timing.ActiveDuration);
        intervalEnd = std::max(zero, std::min(timing.EndTime, timing.ActiveDuration));
      }
      else
      {
        auto activeDuration = timing.ActiveDuration.Time()->count() * 1'000;
        intervalStart = std::max(Seconds {0}, Seconds {std::min(-timing.Delay, activeDuration) / 1'000});
        intervalEnd = std::max(
          Seconds {0},
          Seconds {std::min(timing.EndTime.Time()->count() * 1'000 - timing.Delay, activeDuration) / 1'000});
      }
    }
    else
    {
      iteration = 0;
      currentPhase = PhaseWithoutEffect();
      intervalStart = Seconds {0};
      intervalEnd = Seconds {0};
    }

    bool wasActive = _previousPhase == AnimationEffectPhase::Active;
    bool wasAfter = _previousPhase == AnimationEffectPhase::After;
    bool wasBefore = _previousPhase == AnimationEffectPhase::Before;
    bool wasIdle = _previousPhase == AnimationEffectPhase::Idle;

    bool isActive = currentPhase == AnimationEffectPhase::Active;
    bool isAfter = currentPhase == AnimationEffectPhase::After;
    bool isBefore = currentPhase == AnimationEffectPhase::Before;
    bool isIdle = currentPhase == AnimationEffectPhase::Idle;

    if (IsCSSAnimation())
    {
      // https://drafts.csswg.org/css-animations-2/#events
      if ((wasIdle || wasBefore) && isActive)
      {
        EnqueueDOMEvent(event_names::AnimationStart, intervalStart, EffectTimeAtStart());
      }
      else if ((wasIdle || wasBefore) && isAfter)
      {
        EnqueueDOMEvent(event_names::AnimationStart, intervalStart, EffectTimeAtStart());
        EnqueueDOMEvent(event_names::AnimationEnd, intervalEnd, EffectTimeAtEnd());
      }
      else if (wasActive && isBefore)
      {
        EnqueueDOMEvent(event_names::AnimationEnd, intervalStart, EffectTimeAtEnd());
      }
      else if (wasActive && isActive && _previousIteration != iteration)
      {
        auto iterationBoundary = iteration;
        if (_previousIteration > iteration)
        {
          iterationBoundary++;
        }
        auto elapsedTime = animationEffect ? animationEffect->IterationDuration()
                                               * (iterationBoundary - animationEffect->IterationStart())
                                           : ZeroTime();
        EnqueueDOMEvent(event_names::AnimationIteration, elapsedTime, EffectTimeAtIteration(iteration));
      }
      else if (wasActive && isAfter)
      {
        EnqueueDOMEvent(event_names::AnimationEnd, intervalEnd, EffectTimeAtEnd());
      }
      else if (wasAfter && isActive)
      {
        EnqueueDOMEvent(event_names::AnimationStart, intervalEnd, EffectTimeAtStart());
      }
      else if (wasAfter && isBefore)
      {
        EnqueueDOMEvent(event_names::AnimationStart, intervalEnd, EffectTimeAtStart());
        EnqueueDOMEvent(event_names::AnimationEnd, intervalStart, EffectTimeAtEnd());
      }
      else if ((!wasIdle && !wasAfter) && isIdle)
      {
        EnqueueDOMEvent(event_names::AnimationCancel, cancelationTime, cancelationTime);
      }
    }
    else if (IsCSSTransition())
    {
      // https://drafts.csswg.org/css-transitions-2/#transition-events
      if (wasIdle && (isPending || isBefore))
      {
        EnqueueDOMEvent(event_names::TransitionRun, intervalStart, EffectTimeAtStart());
      }
      else if (wasIdle && isActive)
      {
        auto scheduledEffectTime = EffectTimeAtStart();
        EnqueueDOMEvent(event_names::TransitionRun, intervalStart, scheduledEffectTime);
        EnqueueDOMEvent(event_names::TransitionStart, intervalStart, scheduledEffectTime);
      }
      else if (wasIdle && isAfter)
      {
        EnqueueDOMEvent(event_names::TransitionRun, intervalStart, EffectTimeAtStart());
        EnqueueDOMEvent(event_names::TransitionStart, intervalStart, EffectTimeAtStart());
        EnqueueDOMEvent(event_names::TransitionEnd, intervalEnd, EffectTimeAtEnd());
      }
      else if ((_wasPending || wasBefore) && isActive)
      {
        EnqueueDOMEvent(event_names::TransitionStart, intervalStart, EffectTimeAtStart());
      }
      else if ((_wasPending || wasBefore) && isAfter)
      {
        EnqueueDOMEvent(event_names::TransitionStart, intervalStart, EffectTimeAtStart());
        EnqueueDOMEvent(event_names::TransitionEnd, intervalEnd, EffectTimeAtEnd());
      }
      else if (wasActive && isAfter)
      {
        EnqueueDOMEvent(event_names::TransitionEnd, intervalEnd, EffectTimeAtEnd());
      }
      else if (wasActive && isBefore)
      {
        EnqueueDOMEvent(event_names::TransitionEnd, intervalStart, EffectTimeAtEnd());
      }
      else if (wasAfter && isActive)
      {
        EnqueueDOMEvent(event_names::TransitionStart, intervalEnd, EffectTimeAtStart());
      }
      else if (wasAfter && isBefore)
      {
        EnqueueDOMEvent(event_names::TransitionStart, intervalEnd, EffectTimeAtStart());
        EnqueueDOMEvent(event_names::TransitionEnd, intervalStart, EffectTimeAtEnd());
      }
      else if ((!wasIdle && !wasAfter) && isIdle)
      {
        EnqueueDOMEvent(event_names::TransitionCancel, cancelationTime, cancelationTime);
      }
    }

    _wasPending = isPending;
    _previousPhase = currentPhase;
    _previousIteration = iteration;
  }

  void StyleOriginatedAnimation::EnqueueDOMEvent(DOMStringAtom eventType, WebAnimationTime elapsedTime,
                                                 WebAnimationTime scheduledEffectTime) noexcept
  {
    if (!_owningElement)
    {
      return;
    }

    auto scheduledTimelineTime = [&]() -> Maybe<Seconds>
    {
      if (auto *documentTimeline = DynamicDowncast<DocumentTimeline>(TimelineIgnoringPendingStyle()))
      {
        krys_debug_assert(scheduledEffectTime.Time());
        if (auto scheduledAnimationTime = ConvertAnimationTimeToTimelineTime(*scheduledEffectTime.Time()))
        {
          return documentTimeline->ConvertTimelineTimeToOriginRelativeTime(*scheduledAnimationTime);
        }
      }
      return null;
    }();

    auto time = [&]()
    {
      if (auto seconds = elapsedTime.Time())
      {
        return SecondsToWebAnimationsAPITime(*seconds) / 1'000;
      }
      return 0.0;
    };

    auto event =
      CreateEvent(krys::move(eventType), scheduledTimelineTime, time(), _owningPseudoElementIdentifier);
    event->SetTarget(ShareRefPtr<EventTarget>(_owningElement.get()));
    EnqueueAnimationEvent(krys::move(event));
  }
}
