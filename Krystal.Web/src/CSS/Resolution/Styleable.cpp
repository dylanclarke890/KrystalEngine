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

#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Animation/WebAnimationUtilities.hpp"
#include "Krystal.Web/CSS/Animations/CSSAnimation.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentQueries.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/StyleOriginatedTimelinesController.hpp"
#include "Krystal.Web/CSS/Transitions/CSSTransition.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListItem.hpp"
#include "Krystal.Web/Rendering/GeneratedContent/RenderListMarker.hpp"

namespace krys::web::css
{
  Maybe<Styleable> Styleable::FromRenderer(const RenderElement &renderer) noexcept
  {
    auto pseudoElementType = renderer.Style().GetPseudoElementType();
    if (!pseudoElementType)
    {
      if (auto *element = renderer.GetElement())
      {
        return FromElement(*element);
      }
      return null;
    }

    switch (*pseudoElementType)
    {
      case css::PseudoElementType::Marker:
      {
        auto *ancestor = renderer.Parent();
        while (ancestor)
        {
          auto *renderListItem = DynamicDowncast<RenderListItem>(ancestor);
          if (renderListItem && ancestor->GetElement() && renderListItem->MarkerRenderer() == &renderer)
          {
            return Styleable(*ancestor->GetElement(),
                             css::PseudoElementIdentifier {css::PseudoElementType::Marker});
          }
          ancestor = ancestor->Parent();
        }
        break;
      }
      case css::PseudoElementType::Checkmark:
      case css::PseudoElementType::PickerIcon:
        if (auto *parent = renderer.Parent(); parent && parent->GetElement())
        {
          return Styleable(*parent->GetElement(), css::PseudoElementIdentifier {*pseudoElementType});
        }
        break;
      case css::PseudoElementType::After:
      case css::PseudoElementType::Before:
        if (auto *pseudoElement = DynamicDowncast<PseudoElement>(renderer.GetElement()))
        {
          if (auto *host = pseudoElement->HostElement())
          {
            return Styleable(*host, css::PseudoElementIdentifier {*pseudoElementType});
          }
        }
        break;
      case css::PseudoElementType::Backdrop:
        for (auto &topLayerElement : renderer.GetDocument().TopLayerElements())
        {
          if (topLayerElement->Renderer() && topLayerElement->Renderer()->BackdropRenderer() == &renderer)
          {
            return Styleable(*topLayerElement,
                             css::PseudoElementIdentifier {css::PseudoElementType::Backdrop});
          }
        }
        break;
      default: return null;
    }

    return null;
  }

  void Styleable::SetAnimationsCreatedByMarkup(CSSAnimationCollection collection) const noexcept
  {
    Element.SetAnimationsCreatedByMarkup(PseudoElementIdentifier, krys::move(collection));
  }

  bool Styleable::ComputeAnimationExtent(LayoutRect &bounds) const noexcept
  {
    const auto *animations = Animations();
    if (!animations)
    {
      return false;
    }

    RefPtr<KeyframeEffect> matchingEffect;
    for (const auto &animation : *animations)
    {
      if (auto *keyframeEffect = animation->GetKeyframeEffect())
      {
        if (AnimatablePropertiesContainTransformRelatedProperty(
              keyframeEffect->GetBlendingKeyframes().Properties()))
        {
          matchingEffect = ShareRefPtr(keyframeEffect);
        }
      }
    }

    if (matchingEffect)
    {
      return matchingEffect->ComputeExtentOfTransformAnimation(bounds);
    }

    return true;
  }

  bool Styleable::MayHaveNonZeroOpacity() const noexcept
  {
    const auto *style = BoxStyle();
    if (!style)
    {
      return false;
    }

    if (!style->Opacity().IsTransparent())
    {
      return true;
    }

    if (style->WillChange().ContainsProperty(PropertyId::Opacity))
    {
      return true;
    }

    auto *effectStack = GetKeyframeEffectStack();
    return effectStack && effectStack->ContainsProperty(PropertyId::Opacity);
  }

  bool Styleable::IsRunningAcceleratedAnimationOfProperty(PropertyId property) const noexcept
  {
    auto *effectStack = GetKeyframeEffectStack();
    return effectStack
           && effectStack->HasMatchingEffect(
             [property](const KeyframeEffect &effect)
             { return effect.IsCurrentlyAffectingProperty(property, KeyframeEffect::Accelerated::Yes); });
  }

  bool Styleable::IsRunningAcceleratedTransformRelatedAnimation() const noexcept
  {
    auto *effectStack = GetKeyframeEffectStack();
    return effectStack
           && effectStack->HasMatchingEffect(
             [](const KeyframeEffect &effect)
             { return effect.IsRunningAcceleratedTransformRelatedAnimation(); });
  }

  bool Styleable::HasRunningAcceleratedAnimations() const noexcept
  {
    if (auto *effectStack = GetKeyframeEffectStack())
    {
      if (effectStack->HasAcceleratedEffects(Element.NodeDocument().GetSettings()))
      {
        return true;
      }
    }

    if (const auto *animations = Animations())
    {
      for (const auto &animation : *animations)
      {
        if (auto *keyframeEffect = animation->GetKeyframeEffect())
        {
          if (keyframeEffect->IsRunningAccelerated())
          {
            return true;
          }
        }
      }
    }

    return false;
  }

  const ComputedStyle *Styleable::BoxStyle() const noexcept
  {
    if (!PseudoElementIdentifier)
    {
      return Element.BoxStyle();
    }
    switch (PseudoElementIdentifier->Type)
    {
      case css::PseudoElementType::After:
      case css::PseudoElementType::Before:
      {
        const auto *pseudoElement = PseudoElementIdentifier->Type == css::PseudoElementType::After
                                      ? Element.AfterPseudoElement()
                                      : Element.BeforePseudoElement();
        return pseudoElement ? pseudoElement->BoxStyle() : nullptr;
      }
      case css::PseudoElementType::Marker:
      case css::PseudoElementType::Backdrop:
      case css::PseudoElementType::Checkmark:
      case css::PseudoElementType::PickerIcon:
        // FIXME: Whether it generates a box is asked of its renderer.
        return Renderer() && Element.BoxStyle()
                 ? Element.BoxStyle()->GetCachedPseudoStyle(*PseudoElementIdentifier)
                 : nullptr;
      default: return nullptr;
    }
  }

  RenderElement *Styleable::Renderer() const noexcept
  {
    if (!PseudoElementIdentifier)
    {
      return Element.Renderer();
    }

    switch (PseudoElementIdentifier->Type)
    {
      case css::PseudoElementType::After:
        if (auto *afterPseudoElement = Element.AfterPseudoElement())
        {
          return afterPseudoElement->Renderer();
        }
        break;
      case css::PseudoElementType::Before:
        if (auto *beforePseudoElement = Element.BeforePseudoElement())
        {
          return beforePseudoElement->Renderer();
        }
        break;
      case css::PseudoElementType::Marker:
        if (auto *renderListItem = DynamicDowncast<RenderListItem>(Element.Renderer()))
        {
          auto *markerRenderer = renderListItem->MarkerRenderer();
          if (markerRenderer && !css::computed::HasUsedContentNone(markerRenderer->Style()))
          {
            return markerRenderer;
          }
        }
        break;
      case css::PseudoElementType::Backdrop:
        if (auto *hostRenderer = Element.Renderer())
        {
          return hostRenderer->BackdropRenderer();
        }
        break;
      case css::PseudoElementType::Checkmark:
      case css::PseudoElementType::PickerIcon:
        if (auto *hostRenderer = Element.Renderer())
        {
          for (auto *child = hostRenderer->FirstChild(); child; child = child->NextSibling())
          {
            auto *childElement = DynamicDowncast<RenderElement>(*child);
            if (childElement && childElement->Style().GetPseudoElementType() == PseudoElementIdentifier->Type)
            {
              return childElement;
            }
          }
        }
        break;
      default: break;
    }

    return nullptr;
  }

  UniquePtr<ComputedStyle> Styleable::ComputeAnimatedStyle() const noexcept
  {
    UniquePtr<ComputedStyle> animatedStyle;

    auto *effectStack = GetKeyframeEffectStack();
    if (!effectStack)
    {
      return animatedStyle;
    }

    for (const auto &effect : effectStack->SortedEffects())
    {
      effect->GetAnimatedStyle(animatedStyle);
    }

    return animatedStyle;
  }

  void Styleable::AnimationWasAdded(WebAnimation &animation) const noexcept
  {
    (void)EnsureAnimations().insert(ShareRef(animation));
  }

  namespace
  {
    bool RemoveCSSTransitionFromMap(CSSTransition &transition,
                                    AnimatableCSSPropertyToTransitionMap &cssTransitionsByProperty) noexcept
    {
      auto transitionIterator = cssTransitionsByProperty.find(transition.Property());
      if (transitionIterator == cssTransitionsByProperty.end()
          || transitionIterator->second.get() != &transition)
      {
        return false;
      }

      cssTransitionsByProperty.erase(transitionIterator);
      return true;
    }
  }

  void
    Styleable::RemoveStyleOriginatedAnimationFromListsForOwningElement(WebAnimation &animation) const noexcept
  {
    krys_debug_assert(Is<StyleOriginatedAnimation>(animation));

    if (auto *transition = DynamicDowncast<CSSTransition>(&animation))
    {
      if (!RemoveCSSTransitionFromMap(*transition, EnsureRunningTransitionsByProperty()))
      {
        (void)RemoveCSSTransitionFromMap(*transition, EnsureCompletedTransitionsByProperty());
      }
    }
  }

  void Styleable::AnimationWasRemoved(WebAnimation &animation) const noexcept
  {
    (void)EnsureAnimations().erase(ShareRef(animation));

    // Now, if we're dealing with a CSS Transition, we remove it from the running transitions map. We don't
    // need to do this for CSS Animations because their timing can be set via CSS to end, which would cause
    // this function to be called, but they should remain associated with their owning element until this is
    // changed via a call to the JS API or changing the target element's animation-name property.
    if (Is<CSSTransition>(animation))
    {
      RemoveStyleOriginatedAnimationFromListsForOwningElement(animation);
    }
  }

  void Styleable::ElementWasRemoved() const noexcept
  {
    CancelStyleOriginatedAnimations();
    if (auto *styleOriginatedTimelinesController =
          Element.NodeDocument().GetStyleOriginatedTimelinesController())
    {
      styleOriginatedTimelinesController->StyleableWasRemoved(*this);
    }
  }

  void Styleable::WillChangeRenderer() const noexcept
  {
    if (auto *animations = Animations())
    {
      for (const auto &animation : *animations)
      {
        animation->WillChangeRenderer();
      }
    }
  }

  EnumSet<AnimationImpact>
    Styleable::ApplyKeyframeEffects(ComputedStyle &targetStyle, AnimatableCSSPropertySet &affectedProperties,
                                    const ComputedStyle *previousLastStyleChangeEventStyle,
                                    const StyleResolutionContext &resolutionContext) const noexcept
  {
    return EnsureKeyframeEffectStack().ApplyKeyframeEffects(
      targetStyle, affectedProperties, previousLastStyleChangeEventStyle, resolutionContext);
  }

  void Styleable::CancelStyleOriginatedAnimations() const noexcept
  {
    CancelStyleOriginatedAnimations({});
    if (auto *styleOriginatedTimelinesController =
          Element.NodeDocument().GetStyleOriginatedTimelinesController())
    {
      styleOriginatedTimelinesController->UnregisterNamedTimelinesAssociatedWithElement(*this);
    }
  }

  void Styleable::CancelStyleOriginatedAnimations(
    const WeakStyleOriginatedAnimations &animationsToCancelSilently) const noexcept
  {
    if (auto *animations = Animations())
    {
      // Canceling disassociates animations from the element, which may change the collection.
      List<Ref<WebAnimation>> animationsToCancel(animations->begin(), animations->end());
      for (auto &animation : animationsToCancel)
      {
        if (auto *styleOriginatedAnimation = DynamicDowncast<StyleOriginatedAnimation>(animation.get()))
        {
          auto silently = std::ranges::any_of(animationsToCancelSilently, [&](const auto &weakAnimation)
                                              { return weakAnimation.get() == styleOriginatedAnimation; });
          styleOriginatedAnimation->CancelFromStyle(silently ? WebAnimation::Silently::Yes
                                                             : WebAnimation::Silently::No);
          SetLastStyleChangeEventStyle(nullptr);
        }
      }
    }

    if (auto *effectStack = GetKeyframeEffectStack())
    {
      effectStack->SetCSSAnimationList(null);
    }
    SetAnimationsCreatedByMarkup({});
  }

  void Styleable::QueryContainerDidChange() const noexcept
  {
    auto *animations = Animations();
    if (!animations)
    {
      return;
    }

    List<Ref<WebAnimation>> protectedAnimations(animations->begin(), animations->end());
    for (auto &animation : protectedAnimations)
    {
      RefPtr keyframeEffect = ShareRefPtr(animation->GetKeyframeEffect());
      if (keyframeEffect && keyframeEffect->GetBlendingKeyframes().UsesContainerUnits())
      {
        if (auto *cssAnimation = DynamicDowncast<CSSAnimation>(animation.get()))
        {
          cssAnimation->KeyframesRuleDidChange();
        }
        else
        {
          keyframeEffect->RecomputeKeyframesAtNextOpportunity();
        }
      }
    }
  }
}
