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

#include "Krystal.Web/Css/Animations/CSSAnimation.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/ScrollTimeline.hpp"
#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Css/Animations/CSSAnimationEvent.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/ScrollAnimations/StyleOriginatedTimelinesController.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include <limits>

namespace krys::web::css
{
  Ref<CSSAnimation> CSSAnimation::Create(const css::Styleable &owningElement,
                                         css::computed::Animation &&backingStyleAnimation,
                                         const RenderStyle *oldStyle, const RenderStyle &newStyle,
                                         const css::StyleResolutionContext &resolutionContext) noexcept
  {
    // CSSAnimation should only ever be created with non-"none" animation names.
    auto name = backingStyleAnimation.GetName().TryKeyframesName();
    krys_assert(name);
    Ref<CSSAnimation> result =
      AdoptRef(*new CSSAnimation(owningElement, krys::move(*name), krys::move(backingStyleAnimation)));
    result->Initialize(oldStyle, newStyle, resolutionContext);
    return result;
  }

  CSSAnimation::CSSAnimation(const css::Styleable &styleable, css::computed::ScopedName &&animationName,
                             css::computed::Animation &&backingStyleAnimation) noexcept
      : StyleOriginatedAnimation(styleable), _animationName(krys::move(animationName)),
        _backingStyleAnimation(krys::move(backingStyleAnimation))
  {
  }

  CSSAnimation::~CSSAnimation() noexcept = default;

  void CSSAnimation::SetBackingStyleAnimation(const css::computed::Animation &backingStyleAnimation) noexcept
  {
    _backingStyleAnimation = backingStyleAnimation;
    SyncPropertiesWithBackingAnimation();
  }

  void CSSAnimation::SyncPropertiesWithBackingAnimation() noexcept
  {
    StyleOriginatedAnimation::SyncPropertiesWithBackingAnimation();

    // If we have been disassociated from our original owning element, we should no longer sync any of the
    // `animation-*` CSS properties.
    if (!OwningElement())
    {
      return;
    }

    if (!Effect())
    {
      return;
    }

    SuspendEffectInvalidation();

    // https://drafts.csswg.org/css-animations-2/#animation-timeline
    // When multiple animation-* properties are set simultaneously, animation-timeline is updated first, so
    // e.g. a change to animation-play-state applies to the simultaneously-applied timeline specified in
    // animation-timeline.
    SyncStyleOriginatedTimeline();

    const auto &animation = _backingStyleAnimation;
    Ref animationEffect = ShareRef(*Effect());

    if (!_overriddenProperties.contains(Property::FillMode))
    {
      switch (animation.GetFillMode())
      {
        case css::computed::AnimationFillMode::None: animationEffect->SetFill(FillMode::None); break;
        case css::computed::AnimationFillMode::Backwards:
          animationEffect->SetFill(FillMode::Backwards);
          break;
        case css::computed::AnimationFillMode::Forwards: animationEffect->SetFill(FillMode::Forwards); break;
        case css::computed::AnimationFillMode::Both:     animationEffect->SetFill(FillMode::Both); break;
      }
    }

    if (!_overriddenProperties.contains(Property::Direction))
    {
      switch (animation.GetDirection())
      {
        case css::computed::AnimationDirection::Normal:
          animationEffect->SetDirection(PlaybackDirection::Normal);
          break;
        case css::computed::AnimationDirection::Alternate:
          animationEffect->SetDirection(PlaybackDirection::Alternate);
          break;
        case css::computed::AnimationDirection::Reverse:
          animationEffect->SetDirection(PlaybackDirection::Reverse);
          break;
        case css::computed::AnimationDirection::AlternateReverse:
          animationEffect->SetDirection(PlaybackDirection::AlternateReverse);
          break;
      }
    }

    if (!_overriddenProperties.contains(Property::IterationCount))
    {
      if (auto iterations = animation.GetIterationCount().TryValue())
      {
        (void)animationEffect->SetIterations(iterations->Value);
      }
      else
      {
        (void)animationEffect->SetIterations(std::numeric_limits<double>::infinity());
      }
    }

    if (!_overriddenProperties.contains(Property::Delay))
    {
      animationEffect->SetDelay(Seconds {animation.GetDelay().Value});
    }

    if (!_overriddenProperties.contains(Property::Duration))
    {
      if (auto duration = animation.GetDuration().TryTime())
      {
        animationEffect->SetIterationDuration(Seconds {duration->Value});
      }
      else
      {
        animationEffect->SetIterationDuration(null);
      }
    }

    if (!_overriddenProperties.contains(Property::CompositeOperation))
    {
      if (auto *keyframeEffect = DynamicDowncast<KeyframeEffect>(animationEffect.get()))
      {
        keyframeEffect->SetCompositeWithoutOverridingStyle(animation.GetCompositeOperation());
      }
    }

    if (!_overriddenProperties.contains(Property::RangeStart))
    {
      SetRangeStartWithoutOverridingStyle(
        css::computed::SingleAnimationRangeStart {animation.GetRange().Start});
    }
    if (!_overriddenProperties.contains(Property::RangeEnd))
    {
      SetRangeEndWithoutOverridingStyle(css::computed::SingleAnimationRangeEnd {animation.GetRange().End});
    }

    EffectTimingDidChange();

    // Synchronize the play state
    if (!_overriddenProperties.contains(Property::PlayState))
    {
      auto styleOriginatedPlayState = animation.GetPlayState();
      if (_lastStyleOriginatedPlayState != styleOriginatedPlayState)
      {
        if (styleOriginatedPlayState == css::computed::AnimationPlayState::Running
            && PlayStateIgnoringPendingStyle() == WebAnimation::PlayState::Paused)
        {
          (void)PlayWithoutOverridingStyle();
        }
        else if (styleOriginatedPlayState == css::computed::AnimationPlayState::Paused
                 && PlayStateIgnoringPendingStyle() == WebAnimation::PlayState::Running)
        {
          (void)PauseWithoutOverridingStyle();
        }
      }
      _lastStyleOriginatedPlayState = styleOriginatedPlayState;
    }

    UnsuspendEffectInvalidation();
  }

  css::computed::AnimationPlayState CSSAnimation::BackingAnimationPlayState() const noexcept
  {
    return _backingStyleAnimation.GetPlayState();
  }

  const TimingFunction &CSSAnimation::BackingAnimationTimingFunction() const noexcept
  {
    return _backingStyleAnimation.GetTimingFunction().Value;
  }

  void CSSAnimation::SyncStyleOriginatedTimeline() noexcept
  {
    if (_overriddenProperties.contains(Property::Timeline) || !Effect())
    {
      return;
    }

    SuspendEffectInvalidation();

    krys_debug_assert(OwningElement());
    Ref document = ShareRef(OwningElement()->Element.NodeDocument());

    _backingStyleAnimation.GetTimeline().SwitchOn(
      [&](const css::keywords::Auto &)
      { SetTimelineWithoutOverridingStyle(ShareRefPtr<AnimationTimeline>(document->ExistingTimeline())); },
      [&](const css::keywords::None &) { SetTimelineWithoutOverridingStyle(nullptr); },
      [&](const css::CustomIdentifier &)
      {
        auto &styleOriginatedTimelinesController = document->EnsureStyleOriginatedTimelinesController();
        styleOriginatedTimelinesController.AttachAnimation(*this);
      },
      [&](const css::computed::ScrollFunction &scrollFunction)
      {
        auto scrollTimeline = ScrollTimeline::Create(scrollFunction->Scroller, scrollFunction->Axis);
        scrollTimeline->SetSource(*OwningElement());
        SetTimelineWithoutOverridingStyle(krys::move(scrollTimeline));
      },
      [&](const css::computed::ViewFunction &viewFunction)
      {
        auto viewTimeline = ViewTimeline::Create(null, viewFunction->Axis, viewFunction->Insets);
        viewTimeline->SetSubject(*OwningElement());
        SetTimelineWithoutOverridingStyle(krys::move(viewTimeline));
      });

    // If we're not dealing with a named timeline, we should make sure we have no pending attachment operation
    // for this timeline name.
    if (!_backingStyleAnimation.GetTimeline().IsCustomIdentifier())
    {
      auto &styleOriginatedTimelinesController = document->EnsureStyleOriginatedTimelinesController();
      styleOriginatedTimelinesController.RemovePendingOperationsForCSSAnimation(*this);
    }

    UnsuspendEffectInvalidation();
  }

  AnimationTimeline *CSSAnimation::Timeline() const noexcept
  {
    FlushPendingStyleChanges();
    return StyleOriginatedAnimation::Timeline();
  }

  void CSSAnimation::SetTimeline(RefPtr<AnimationTimeline> timeline) noexcept
  {
    _overriddenProperties.Add(Property::Timeline);
    StyleOriginatedAnimation::SetTimeline(krys::move(timeline));
  }

  void CSSAnimation::SetRangeStart(TimelineRangeValue range) noexcept
  {
    _overriddenProperties.Add(Property::RangeStart);
    StyleOriginatedAnimation::SetRangeStart(krys::move(range));
  }

  void CSSAnimation::SetRangeEnd(TimelineRangeValue range) noexcept
  {
    _overriddenProperties.Add(Property::RangeEnd);
    StyleOriginatedAnimation::SetRangeEnd(krys::move(range));
  }

  ExceptionOr<void> CSSAnimation::Play() noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After a successful call to play() or pause() on a CSSAnimation, any subsequent change to the
    // animation-play-state will no longer cause the CSSAnimation to be played or paused.

    auto retVal = StyleOriginatedAnimation::Play();
    if (!retVal.HasException())
    {
      _overriddenProperties.Add(Property::PlayState);
    }
    return retVal;
  }

  ExceptionOr<void> CSSAnimation::Pause() noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After a successful call to play() or pause() on a CSSAnimation, any subsequent change to the
    // animation-play-state will no longer cause the CSSAnimation to be played or paused.

    auto retVal = StyleOriginatedAnimation::Pause();
    if (!retVal.HasException())
    {
      _overriddenProperties.Add(Property::PlayState);
    }
    return retVal;
  }

  void CSSAnimation::SetEffect(RefPtr<AnimationEffect> newEffect) noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After successfully setting the effect of a CSSAnimation to null or some AnimationEffect other than the
    // original KeyframeEffect, all subsequent changes to animation properties other than animation-name or
    // animation-play-state will not be reflected in that animation. Similarly, any change to matching
    // @keyframes rules will not be reflected in that animation. However, if the last matching @keyframes rule
    // is removed the animation must still be canceled.

    RefPtr previousEffect = ShareRefPtr(Effect());
    StyleOriginatedAnimation::SetEffect(krys::move(newEffect));
    if (Effect() != previousEffect.get())
    {
      _overriddenProperties.Add(Property::Duration);
      _overriddenProperties.Add(Property::TimingFunction);
      _overriddenProperties.Add(Property::IterationCount);
      _overriddenProperties.Add(Property::Direction);
      _overriddenProperties.Add(Property::Delay);
      _overriddenProperties.Add(Property::FillMode);
      _overriddenProperties.Add(Property::Keyframes);
      _overriddenProperties.Add(Property::CompositeOperation);
    }
  }

  ExceptionOr<void> CSSAnimation::SetStartTime(const Maybe<WebAnimationTime> &startTime) noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After a successful call to reverse() on a CSSAnimation or after successfully setting the startTime on a
    // CSSAnimation, if, as a result of that call the play state of the CSSAnimation changes to or from the
    // paused play state, any subsequent change to the animation-play-state will no longer cause the
    // CSSAnimation to be played or paused.

    auto previousPlayState = PlayStateIgnoringPendingStyle();
    auto result = StyleOriginatedAnimation::SetStartTime(startTime);
    if (result.HasException())
    {
      return result.ReleaseException();
    }
    auto currentPlayState = PlayStateIgnoringPendingStyle();
    if (currentPlayState != previousPlayState
        && (currentPlayState == PlayState::Paused || previousPlayState == PlayState::Paused))
    {
      _overriddenProperties.Add(Property::PlayState);
    }

    return {};
  }

  ExceptionOr<void> CSSAnimation::Reverse() noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After a successful call to reverse() on a CSSAnimation or after successfully setting the startTime on a
    // CSSAnimation, if, as a result of that call the play state of the CSSAnimation changes to or from the
    // paused play state, any subsequent change to the animation-play-state will no longer cause the
    // CSSAnimation to be played or paused.

    auto previousPlayState = PlayStateIgnoringPendingStyle();
    auto retVal = StyleOriginatedAnimation::Reverse();
    if (!retVal.HasException())
    {
      auto currentPlayState = PlayStateIgnoringPendingStyle();
      if (currentPlayState != previousPlayState
          && (currentPlayState == PlayState::Paused || previousPlayState == PlayState::Paused))
      {
        _overriddenProperties.Add(Property::PlayState);
      }
    }
    return retVal;
  }

  void CSSAnimation::EffectTimingWasUpdatedFromAPI(const OptionalEffectTiming &timing) noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After a successful call to updateTiming() on the KeyframeEffect associated with a CSSAnimation, for
    // each property included in the timing parameter, any subsequent change to a corresponding animation
    // property will not be reflected in that animation.

    if (timing.Duration)
    {
      _overriddenProperties.Add(Property::Duration);
    }

    if (timing.Iterations)
    {
      _overriddenProperties.Add(Property::IterationCount);
    }

    if (timing.Delay)
    {
      _overriddenProperties.Add(Property::Delay);
    }

    if (timing.Easing)
    {
      _overriddenProperties.Add(Property::TimingFunction);
    }

    if (timing.Fill)
    {
      _overriddenProperties.Add(Property::FillMode);
    }

    if (timing.Direction)
    {
      _overriddenProperties.Add(Property::Direction);
    }
  }

  void CSSAnimation::EffectKeyframesWereSetFromAPI() noexcept
  {
    // https://drafts.csswg.org/css-animations-2/#animations

    // After a successful call to setKeyframes() on the KeyframeEffect associated with a CSSAnimation, any
    // subsequent change to matching @keyframes rules or the resolved value of the animation-timing-function
    // property for the target element will not be reflected in that animation.
    _overriddenProperties.Add(Property::Keyframes);
    _overriddenProperties.Add(Property::TimingFunction);
  }

  void CSSAnimation::EffectCompositeOperationWasSetFromAPI() noexcept
  {
    _overriddenProperties.Add(Property::CompositeOperation);
  }

  void CSSAnimation::KeyframesRuleDidChange() noexcept
  {
    if (_overriddenProperties.contains(Property::Keyframes))
    {
      return;
    }

    RefPtr keyframeEffect = ShareRefPtr(GetKeyframeEffect());
    if (!keyframeEffect)
    {
      return;
    }

    auto owningElement = OwningElement();
    if (!owningElement)
    {
      return;
    }

    keyframeEffect->RecomputeKeyframesAtNextOpportunity();
    owningElement->KeyframesRuleDidChange();
  }

  void CSSAnimation::UpdateKeyframesIfNeeded(const RenderStyle *oldStyle, const RenderStyle &newStyle,
                                             const css::StyleResolutionContext &resolutionContext) noexcept
  {
    RefPtr keyframeEffect = ShareRefPtr(GetKeyframeEffect());
    if (!keyframeEffect)
    {
      return;
    }

    if (keyframeEffect->GetBlendingKeyframes().IsEmpty())
    {
      keyframeEffect->ComputeStyleOriginatedAnimationBlendingKeyframes(oldStyle, newStyle, resolutionContext);
    }
  }

  Ref<StyleOriginatedAnimationEvent>
    CSSAnimation::CreateEvent(DOMStringAtom eventType, Maybe<Seconds> scheduledTime, double elapsedTime,
                              const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
  {
    return CreateRef<CSSAnimationEvent>(eventType, this, scheduledTime, elapsedTime, pseudoElementIdentifier,
                                        _animationName.Name.ToString());
  }
}
