/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Animations/CSSAnimationUpdates.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Css/Animations/CSSAnimation.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Resolution/StyleResolver.hpp"
#include "Krystal.Web/Css/Resolution/StyleScope.hpp"
#include "Krystal.Web/Css/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::css
{
  namespace
  {
    bool KeyframesRuleExistsForAnimation(web::Element &element,
                                         const css::computed::ScopedName &animationName) noexcept
    {
      return StyleScope::ResolveTreeScopedReference(
        element, animationName,
        [](const StyleScope &scope, const CSSOMStringAtom &name) -> bool
        {
          if (auto *resolver = scope.ResolverIfExists())
          {
            return resolver->IsAnimationNameValid(name.ToString());
          }
          return false;
        });
    }

    bool AnimationListContainsNewlyValidAnimation(const Styleable &styleable,
                                                  const css::computed::Animations &animations) noexcept
    {
      auto &keyframeEffectStack = styleable.EnsureKeyframeEffectStack();
      if (!keyframeEffectStack.HasInvalidCSSAnimationNames())
      {
        return false;
      }

      for (const auto &currentAnimation : animations.UsedValues())
      {
        if (auto keyframesName = currentAnimation.GetName().TryKeyframesName();
            keyframesName && !keyframesName->Name.View().empty()
            && keyframeEffectStack.ContainsInvalidCSSAnimationName(keyframesName->Name.ToString())
            && KeyframesRuleExistsForAnimation(styleable.Element, *keyframesName))
        {
          return true;
        }
      }

      return false;
    }
  }

  void UpdateCSSAnimations(const Styleable &styleable, const RenderStyle *currentStyle,
                           const RenderStyle &afterChangeStyle,
                           const StyleResolutionContext &resolutionContext,
                           WeakStyleOriginatedAnimations &newStyleOriginatedAnimations,
                           IsInDisplayNoneTree isInDisplayNoneTree) noexcept
  {
    auto &keyframeEffectStack = styleable.EnsureKeyframeEffectStack();

    // In case &styleable element is newly getting a "display: none" we need to cancel all of its animations
    // and disregard new ones.
    if ((!currentStyle || currentStyle->Display() != css::computed::Display::None)
        && afterChangeStyle.Display() == css::computed::Display::None)
    {
      List<Ref<css::CSSAnimation>> animationsToCancel(styleable.AnimationsCreatedByMarkup().begin(),
                                                      styleable.AnimationsCreatedByMarkup().end());
      for (auto &cssAnimation : animationsToCancel)
      {
        cssAnimation->CancelFromStyle();
      }
      keyframeEffectStack.SetCSSAnimationList(null);
      styleable.SetAnimationsCreatedByMarkup({});
      return;
    }

    const auto &currentAnimationList = afterChangeStyle.Animations();
    const auto &previousAnimationList = keyframeEffectStack.CSSAnimationList();
    if (!styleable.Element.HasPendingKeyframesUpdate(styleable.PseudoElementIdentifier)
        && previousAnimationList && !previousAnimationList->IsInitial() && afterChangeStyle.HasAnimations()
        && *previousAnimationList == afterChangeStyle.Animations()
        && !AnimationListContainsNewlyValidAnimation(styleable, afterChangeStyle.Animations()))
    {
      return;
    }

    CSSAnimationCollection newAnimations;
    auto &previousAnimations = styleable.AnimationsCreatedByMarkup();

    keyframeEffectStack.ClearInvalidCSSAnimationNames();

    // https://www.w3.org/TR/css-animations-1/#animations
    // The same @keyframes rule name may be repeated within an animation-name. Changes to the animation-name
    // update existing animations by iterating over the new list of animations from last to first, and, for
    // each animation, finding the last matching animation in the list of existing animations. If a match is
    // found, the existing animation is updated using the animation properties corresponding to its position
    // in the new list of animations, whilst maintaining its current playback time as described above. The
    // matching animation is removed from the existing list of animations such that it will not match twice.
    // If a match is not found, a new animation is created. As a result, updating animation-name from ‘a’ to
    // ‘a, a’ will cause the existing animation for ‘a’ to become the second animation in the list and a new
    // animation will be created for the first item in the list.
    if (!currentAnimationList.IsInitial())
    {
      auto usedValues = currentAnimationList.UsedValues();
      for (auto it = usedValues.rbegin(); it != usedValues.rend(); ++it)
      {
        const auto &currentAnimation = *it;
        auto keyframesName = currentAnimation.GetName().TryKeyframesName();
        if (!keyframesName || keyframesName->Name.View().empty())
        {
          continue;
        }

        if (!KeyframesRuleExistsForAnimation(styleable.Element, *keyframesName))
        {
          keyframeEffectStack.AddInvalidCSSAnimationName(keyframesName->Name.ToString());
          continue;
        }

        const auto &currentAnimationName = keyframesName->Name;
        bool foundMatchingAnimation = false;
        for (const auto &previousAnimation : previousAnimations)
        {
          if (previousAnimation->AnimationName() == currentAnimationName)
          {
            Ref matchingAnimation = previousAnimation;
            // Timing properties or play state may have changed so we need to update the backing animation
            // with the Animation found in the current style.
            matchingAnimation->SetBackingStyleAnimation(currentAnimation);
            // Keyframes may have been cleared if the @keyframes rules was changed since the last style
            // update, so we must ensure keyframes are picked up.
            matchingAnimation->UpdateKeyframesIfNeeded(currentStyle, afterChangeStyle, resolutionContext);
            newStyleOriginatedAnimations.push_back(
              CreateWeakPtr<css::StyleOriginatedAnimation>(matchingAnimation.get()));
            (void)newAnimations.insert(matchingAnimation);
            // Remove the matched animation from the list of previous animations so we may not match it again.
            (void)previousAnimations.erase(matchingAnimation);
            foundMatchingAnimation = true;
            break;
          }
        }

        if (!foundMatchingAnimation && isInDisplayNoneTree == IsInDisplayNoneTree::No)
        {
          auto cssAnimation =
            css::CSSAnimation::Create(styleable, css::computed::Animation {currentAnimation}, currentStyle,
                                      afterChangeStyle, resolutionContext);
          newStyleOriginatedAnimations.push_back(
            CreateWeakPtr<css::StyleOriginatedAnimation>(cssAnimation.get()));
          (void)newAnimations.insert(krys::move(cssAnimation));
        }
      }
    }

    // Any animation found in previousAnimations but not found in newAnimations is not longer current and
    // should be canceled.
    List<Ref<css::CSSAnimation>> remainingAnimations(previousAnimations.begin(), previousAnimations.end());
    for (auto &previousAnimation : remainingAnimations)
    {
      if (!newAnimations.contains(previousAnimation))
      {
        if (previousAnimation->OwningElement())
        {
          previousAnimation->CancelFromStyle();
        }
      }
    }

    styleable.SetAnimationsCreatedByMarkup(krys::move(newAnimations));

    keyframeEffectStack.SetCSSAnimationList(css::computed::Animations {currentAnimationList});
    styleable.Element.CSSAnimationsDidUpdate(styleable.PseudoElementIdentifier);
  }
}
