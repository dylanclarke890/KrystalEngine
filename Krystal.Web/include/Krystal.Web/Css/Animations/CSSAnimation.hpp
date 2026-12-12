/*
 * Copyright (C) 2018 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Web/Animation/Timing/OptionalEffectTiming.hpp"
#include "Krystal.Web/Css/Animations/Computed/Animation.hpp"
#include "Krystal.Web/Css/Animations/StyleOriginatedAnimation.hpp"
#include "Krystal.Web/Css/Scoping/Computed/ScopedName.hpp"

namespace krys::web::css
{
  /// @brief A CSS animation's property that stops following the style once it's changed through the Web
  /// Animations interfaces.
  enum class CSSAnimationProperty : uint8
  {
    Name,
    Duration,
    TimingFunction,
    IterationCount,
    Direction,
    PlayState,
    Delay,
    FillMode,
    Keyframes,
    CompositeOperation,
    Timeline,
    RangeStart,
    RangeEnd,
  };

  consteval CSSAnimationProperty MaxEnumValue(CSSAnimationProperty) noexcept
  {
    return CSSAnimationProperty::RangeEnd;
  }

  /// @brief An animation created by an element's `animation` properties from an `@keyframes` rule.
  /// @see https://drafts.csswg.org/css-animations-2/#cssanimation
  class CSSAnimation final : public StyleOriginatedAnimation
  {
    using Property = CSSAnimationProperty;

  private:
    computed::ScopedName _animationName;
    EnumSet<Property> _overriddenProperties;
    Maybe<computed::AnimationPlayState> _lastStyleOriginatedPlayState;
    computed::Animation _backingStyleAnimation;

    CSSAnimation(const Styleable &styleable, computed::ScopedName &&animationName,
                 computed::Animation &&backingStyleAnimation) noexcept;

  public:
    ~CSSAnimation() noexcept override;

    /// @attention @p backingStyleAnimation must name keyframes (not `none`).
    KRYS_NODISCARD static Ref<CSSAnimation> Create(const Styleable &owningElement,
                                                   computed::Animation &&backingStyleAnimation,
                                                   const ComputedStyle *oldStyle,
                                                   const ComputedStyle &newStyle,
                                                   const StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD bool IsCSSAnimation() const noexcept final
    {
      return true;
    }

    /// @see https://drafts.csswg.org/css-animations-2/#dom-cssanimation-animationname
    KRYS_NODISCARD const CSSOMStringAtom &AnimationName() const noexcept
    {
      return _animationName.Name;
    }

    KRYS_NODISCARD const computed::ScopedName &ScopedAnimationName() const noexcept
    {
      return _animationName;
    }

    void EffectTimingWasUpdatedFromAPI(const OptionalEffectTiming &timing) noexcept;

    void EffectKeyframesWereSetFromAPI() noexcept;

    void EffectCompositeOperationWasSetFromAPI() noexcept;

    /// @brief Recomputes the keyframes, since the `@keyframes` rule they're from changed.
    void KeyframesRuleDidChange() noexcept;

    void UpdateKeyframesIfNeeded(const ComputedStyle *oldStyle, const ComputedStyle &newStyle,
                                 const StyleResolutionContext &resolutionContext) noexcept;

    void SyncStyleOriginatedTimeline() noexcept;

    KRYS_NODISCARD const computed::Animation &BackingStyleAnimation() const noexcept
    {
      return _backingStyleAnimation;
    }

    void SetBackingStyleAnimation(const computed::Animation &backingStyleAnimation) noexcept;

    // The Web Animations interface: what it changes no longer follows the animation's style.
    KRYS_NODISCARD AnimationTimeline *Timeline() const noexcept final;

    void SetTimeline(RefPtr<AnimationTimeline> timeline) noexcept final;

    void SetRangeStart(TimelineRangeValue range) noexcept final;

    void SetRangeEnd(TimelineRangeValue range) noexcept final;

    ExceptionOr<void> Play() noexcept final;

    ExceptionOr<void> Pause() noexcept final;

    void SetEffect(RefPtr<AnimationEffect> newEffect) noexcept final;

    ExceptionOr<void> SetStartTime(const Maybe<WebAnimationTime> &startTime) noexcept final;

    ExceptionOr<void> Reverse() noexcept final;

  private:
    void SyncPropertiesWithBackingAnimation() noexcept final;

    KRYS_NODISCARD computed::AnimationPlayState BackingAnimationPlayState() const noexcept final;

    KRYS_NODISCARD const krys::TimingFunction &BackingAnimationTimingFunction() const noexcept final;

    KRYS_NODISCARD Ref<StyleOriginatedAnimationEvent>
      CreateEvent(DOMStringAtom eventType, Maybe<Seconds> scheduledTime, double elapsedTime,
                  const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_WEB_ANIMATION(krys::web::css::CSSAnimation, IsCSSAnimation())
