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

#include "Krystal.Web/Css/Transitions/CSSTransition.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Animation/AnimationEffect.hpp"
#include "Krystal.Web/Animation/WebAnimationUtilities.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/Transitions/CSSTransitionEvent.hpp"

namespace krys::web::css
{
  Ref<CSSTransition> CSSTransition::Create(const Styleable &owningElement,
                                           const AnimatableCSSProperty &property, Seconds generationTime,
                                           const computed::Transition &backingStyleTransition,
                                           const ComputedStyle &oldStyle, const ComputedStyle &newStyle,
                                           Seconds delay, Seconds duration,
                                           const ComputedStyle &reversingAdjustedStartStyle,
                                           double reversingShorteningFactor) noexcept
  {
    Ref<CSSTransition> result =
      AdoptRef(*new CSSTransition(owningElement, property, generationTime, backingStyleTransition, newStyle,
                                  reversingAdjustedStartStyle, reversingShorteningFactor));
    result->Initialize(&oldStyle, newStyle, {nullptr});
    result->SetTimingProperties(delay, duration);
    return result;
  }

  CSSTransition::CSSTransition(const Styleable &styleable, AnimatableCSSProperty property,
                               Seconds generationTime, computed::Transition backingStyleTransition,
                               const ComputedStyle &targetStyle,
                               const ComputedStyle &reversingAdjustedStartStyle,
                               double reversingShorteningFactor) noexcept
      : StyleOriginatedAnimation(styleable), _property(krys::move(property)), _generationTime(generationTime),
        _targetStyle(ComputedStyle::ClonePtr(targetStyle)),
        _reversingAdjustedStartStyle(ComputedStyle::ClonePtr(reversingAdjustedStartStyle)),
        _reversingShorteningFactor(reversingShorteningFactor),
        _backingStyleTransition(krys::move(backingStyleTransition))
  {
  }

  CSSTransition::~CSSTransition() noexcept = default;

  void CSSTransition::AnimationDidFinish() noexcept
  {
    StyleOriginatedAnimation::AnimationDidFinish();

    if (auto owningElement = OwningElement())
    {
      owningElement->RemoveStyleOriginatedAnimationFromListsForOwningElement(*this);
    }
  }

  void CSSTransition::SetTimingProperties(Seconds delay, Seconds duration) noexcept
  {
    SuspendEffectInvalidation();

    // This method is only called from CSSTransition::Create() where we're guaranteed to have an effect.
    Ref animationEffect = ShareRef(*Effect());

    // In order for CSS Transitions to be seeked backwards, they need to have their fill mode set to backwards
    // such that the original CSS value applied prior to the transition is used for a negative current time.
    animationEffect->SetFill(FillMode::Backwards);
    animationEffect->SetDelay(delay);
    animationEffect->SetIterationDuration(duration);
    animationEffect->SetTimingFunction(_backingStyleTransition.GetTimingFunction().Value);
    EffectTimingDidChange();

    UnsuspendEffectInvalidation();
  }

  Ref<StyleOriginatedAnimationEvent>
    CSSTransition::CreateEvent(DOMStringAtom eventType, Maybe<Seconds> scheduledTime, double elapsedTime,
                               const Maybe<PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
  {
    return CreateRef<CSSTransitionEvent>(eventType, this, scheduledTime, elapsedTime, pseudoElementIdentifier,
                                         TransitionProperty().ToString());
  }

  CSSOMStringAtom CSSTransition::TransitionProperty() const noexcept
  {
    return AnimatablePropertyAsString(_property);
  }

  computed::AnimationPlayState CSSTransition::BackingAnimationPlayState() const noexcept
  {
    return computed::AnimationPlayState::Running;
  }

  const TimingFunction &CSSTransition::BackingAnimationTimingFunction() const noexcept
  {
    return _backingStyleTransition.GetTimingFunction().Value;
  }
}
