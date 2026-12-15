/*
 * Copyright (C) 2019-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Animation/WebAnimationUtilities.hpp"
#include "Krystal.Web/Animation/Events/AnimationPlaybackEvent.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Css/Animations/CSSAnimation.hpp"
#include "Krystal.Web/Css/Animations/CSSAnimationEvent.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Selectors/SelectorParser.hpp"
#include "Krystal.Web/Css/Selectors/SelectorParserContext.hpp"
#include "Krystal.Web/Css/Transitions/CSSTransition.hpp"
#include "Krystal.Web/Css/Transitions/CSSTransitionEvent.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Dom/Trees/TreeQueries.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool CompareStyleOriginatedAnimationOwningElementPositionsInDocumentTreeOrder(
      const css::Styleable &a, const css::Styleable &b) noexcept
    {
      // We should not ever be calling this function with two Elements that are the same. If that were the
      // case, then comparing objects of this kind would yield inconsistent results when comparing A == B and
      // B == A. As such, this function should be called with std::stable_sort().
      krys_assert(a != b);

      // With regard to pseudo-elements, the sort order is as follows:
      //
      //     - element
      //     - ::marker
      //     - ::before
      //     - any other pseudo-elements not mentioned specifically in this list, sorted in ascending order by
      //       the Unicode codepoints that make up each selector
      //     - ::after
      //     - element children
      enum SortingIndex : uint8
      {
        NotPseudo,
        Marker,
        Before,
        FirstLetter,
        FirstLine,
        GrammarError,
        Highlight,
        Selection,
        SpellingError,
        TargetText,
        Checkmark,
        PickerIcon,
        After,
        Other,
      };

      auto sortingIndex =
        [](const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) -> SortingIndex
      {
        if (!pseudoElementIdentifier)
        {
          return NotPseudo;
        }

        switch (pseudoElementIdentifier->Type)
        {
          case css::PseudoElementType::Marker:        return Marker;
          case css::PseudoElementType::Before:        return Before;
          case css::PseudoElementType::FirstLetter:   return FirstLetter;
          case css::PseudoElementType::FirstLine:     return FirstLine;
          case css::PseudoElementType::GrammarError:  return GrammarError;
          case css::PseudoElementType::Highlight:     return Highlight;
          case css::PseudoElementType::Selection:     return Selection;
          case css::PseudoElementType::SpellingError: return SpellingError;
          case css::PseudoElementType::TargetText:    return TargetText;
          case css::PseudoElementType::After:         return After;
          case css::PseudoElementType::Checkmark:     return Checkmark;
          case css::PseudoElementType::PickerIcon:    return PickerIcon;
          default:                                    krys_debug_assert(false); return Other;
        }
      };

      if (&a.Element == &b.Element)
      {
        auto aSortingIndex = sortingIndex(a.PseudoElementIdentifier);
        auto bSortingIndex = sortingIndex(b.PseudoElementIdentifier);
        krys_debug_assert(aSortingIndex != bSortingIndex);
        return aSortingIndex < bSortingIndex;
      }

      return dom::TreeQueries::IsPreceding(a.Element, b.Element);
    }

    KRYS_NODISCARD bool CompareCSSTransitions(const css::CSSTransition &a,
                                              const css::CSSTransition &b) noexcept
    {
      auto aOwningElement = a.OwningElement();
      auto bOwningElement = b.OwningElement();
      krys_debug_assert(aOwningElement);
      krys_debug_assert(bOwningElement);

      // If the owning element of A and B differs, sort A and B by tree order of their corresponding owning
      // elements.
      if (*aOwningElement != *bOwningElement)
      {
        return CompareStyleOriginatedAnimationOwningElementPositionsInDocumentTreeOrder(*aOwningElement,
                                                                                        *bOwningElement);
      }

      // Otherwise, if A and B have different transition generation values, sort by their corresponding
      // transition generation in ascending order.
      if (a.GenerationTime() != b.GenerationTime())
      {
        return a.GenerationTime() < b.GenerationTime();
      }

      // Otherwise, sort A and B in ascending order by the Unicode codepoints that make up the expanded
      // transition property name of each transition (i.e. without attempting case conversion and such that
      // ‘-moz-column-width’ sorts before ‘column-width’).
      return a.TransitionProperty().View() < b.TransitionProperty().View();
    }

    KRYS_NODISCARD bool CompareCSSAnimations(const css::CSSAnimation &a, const css::CSSAnimation &b) noexcept
    {
      // https://drafts.csswg.org/css-animations-2/#animation-composite-order
      auto aOwningElement = a.OwningElement();
      auto bOwningElement = b.OwningElement();
      krys_debug_assert(aOwningElement);
      krys_debug_assert(bOwningElement);

      // If the owning element of A and B differs, sort A and B by tree order of their corresponding owning
      // elements.
      if (*aOwningElement != *bOwningElement)
      {
        return CompareStyleOriginatedAnimationOwningElementPositionsInDocumentTreeOrder(*aOwningElement,
                                                                                        *bOwningElement);
      }

      // Sort A and B based on their position in the computed value of the animation-name property of the
      // (common) owning element.
      const auto &cssAnimationList = aOwningElement->EnsureKeyframeEffectStack().CSSAnimationList();
      krys_debug_assert(cssAnimationList);
      krys_debug_assert(!cssAnimationList->IsInitial());

      const auto &aBackingAnimation = a.BackingStyleAnimation();
      const auto &bBackingAnimation = b.BackingStyleAnimation();
      for (const auto &animation : cssAnimationList->UsedValues())
      {
        if (animation.SortingIdentity() == aBackingAnimation.SortingIdentity())
        {
          return true;
        }
        if (animation.SortingIdentity() == bBackingAnimation.SortingIdentity())
        {
          return false;
        }
      }

      // We should have found either of those CSS animations in the CSS animations list.
      krys_unreachable();
    }

    template <typename T>
    KRYS_NODISCARD Maybe<bool> CompareStyleOriginatedAnimationEvents(const AnimationEventBase &a,
                                                                     const AnimationEventBase &b) noexcept
    {
      auto *aAsStyleOriginatedAnimationEvent = DynamicDowncast<T>(&a);
      auto *bAsStyleOriginatedAnimationEvent = DynamicDowncast<T>(&b);
      if (!aAsStyleOriginatedAnimationEvent && !bAsStyleOriginatedAnimationEvent)
      {
        return null;
      }

      if (!!aAsStyleOriginatedAnimationEvent != !!bAsStyleOriginatedAnimationEvent)
      {
        return !bAsStyleOriginatedAnimationEvent;
      }

      auto aScheduledTime = a.ScheduledTime();
      auto bScheduledTime = b.ScheduledTime();
      if (aScheduledTime != bScheduledTime)
      {
        return aScheduledTime < bScheduledTime;
      }

      RefPtr aTarget = a.Target();
      RefPtr bTarget = b.Target();
      if (aTarget == bTarget)
      {
        return false;
      }

      auto aStyleable = css::Styleable(*DynamicDowncast<Element>(DynamicDowncast<Node>(aTarget.get())),
                                       aAsStyleOriginatedAnimationEvent->PseudoElementIdentifier());
      auto bStyleable = css::Styleable(*DynamicDowncast<Element>(DynamicDowncast<Node>(bTarget.get())),
                                       bAsStyleOriginatedAnimationEvent->PseudoElementIdentifier());
      return CompareStyleOriginatedAnimationOwningElementPositionsInDocumentTreeOrder(aStyleable, bStyleable);
    }
  }

  bool CompareAnimationsByCompositeOrder(const WebAnimation &a, const WebAnimation &b) noexcept
  {
    // We should not ever be calling this function with two WebAnimation objects that are the same. If that
    // were the case, then comparing objects of this kind would yield inconsistent results when comparing A ==
    // B and B == A. As such, this function should be called with std::stable_sort().
    krys_assert(&a != &b);

    auto *aAsStyleOriginatedAnimation = DynamicDowncast<css::StyleOriginatedAnimation>(&a);
    bool aHasOwningElement = aAsStyleOriginatedAnimation && aAsStyleOriginatedAnimation->OwningElement();
    auto *bAsStyleOriginatedAnimation = DynamicDowncast<css::StyleOriginatedAnimation>(&b);
    bool bHasOwningElement = bAsStyleOriginatedAnimation && bAsStyleOriginatedAnimation->OwningElement();

    // CSS Transitions sort first.
    auto *aAsCSSTransition = aHasOwningElement ? DynamicDowncast<css::CSSTransition>(&a) : nullptr;
    auto *bAsCSSTransition = bHasOwningElement ? DynamicDowncast<css::CSSTransition>(&b) : nullptr;
    if (aAsCSSTransition || bAsCSSTransition)
    {
      if (!!aAsCSSTransition == !!bAsCSSTransition)
      {
        return CompareCSSTransitions(*aAsCSSTransition, *bAsCSSTransition);
      }
      return !bAsCSSTransition;
    }

    // CSS Animations sort next.
    auto *aAsCSSAnimation = aHasOwningElement ? DynamicDowncast<css::CSSAnimation>(&a) : nullptr;
    auto *bAsCSSAnimation = bHasOwningElement ? DynamicDowncast<css::CSSAnimation>(&b) : nullptr;
    if (aAsCSSAnimation || bAsCSSAnimation)
    {
      if (!!aAsCSSAnimation == !!bAsCSSAnimation)
      {
        return CompareCSSAnimations(*aAsCSSAnimation, *bAsCSSAnimation);
      }
      return !bAsCSSAnimation;
    }

    // JS-originated animations sort last based on their position in the global animation list.
    // https://drafts.csswg.org/web-animations-1/#animation-composite-order
    krys_assert(a.GlobalPosition() != b.GlobalPosition());
    return a.GlobalPosition() < b.GlobalPosition();
  }

  bool CompareAnimationEventsByCompositeOrder(const AnimationEventBase &a,
                                              const AnimationEventBase &b) noexcept
  {
    // AnimationPlaybackEvent instances sort first.
    bool aIsPlaybackEvent = Is<AnimationPlaybackEvent>(a);
    bool bIsPlaybackEvent = Is<AnimationPlaybackEvent>(b);
    if (aIsPlaybackEvent || bIsPlaybackEvent)
    {
      if (aIsPlaybackEvent != bIsPlaybackEvent)
      {
        return !bIsPlaybackEvent;
      }

      if (a.Animation() == b.Animation())
      {
        return false;
      }

      // https://drafts.csswg.org/web-animations-1/#update-animations-and-send-events
      // 1. Sort the events by their scheduled event time such that events that were scheduled to occur
      // earlier, sort before events scheduled to occur later and events whose scheduled event time is
      // unresolved sort before events with a resolved scheduled event time.
      auto aScheduledTime = a.ScheduledTime();
      auto bScheduledTime = b.ScheduledTime();
      if (aScheduledTime != bScheduledTime)
      {
        if (aScheduledTime && bScheduledTime)
        {
          return *aScheduledTime < *bScheduledTime;
        }
        return !bScheduledTime;
      }

      // 2. Within events with equal scheduled event times, sort by their composite order.

      // CSS Transitions sort first.
      bool aIsCSSTransition = a.Animation() && Is<css::CSSTransition>(*a.Animation());
      bool bIsCSSTransition = b.Animation() && Is<css::CSSTransition>(*b.Animation());
      if (aIsCSSTransition || bIsCSSTransition)
      {
        if (aIsCSSTransition == bIsCSSTransition)
        {
          return false;
        }
        return !bIsCSSTransition;
      }

      // CSS Animations sort next.
      bool aIsCSSAnimation = a.Animation() && a.Animation()->IsCSSAnimation();
      bool bIsCSSAnimation = b.Animation() && b.Animation()->IsCSSAnimation();
      if (aIsCSSAnimation || bIsCSSAnimation)
      {
        if (aIsCSSAnimation == bIsCSSAnimation)
        {
          return false;
        }
        return !bIsCSSAnimation;
      }

      // JS-originated animations sort last based on their position in the global animation list.
      RefPtr aAnimation = ShareRefPtr(a.Animation());
      RefPtr bAnimation = ShareRefPtr(b.Animation());
      if (aAnimation == bAnimation)
      {
        return false;
      }

      krys_assert(aAnimation);
      krys_assert(bAnimation);
      krys_assert(aAnimation->GlobalPosition() != bAnimation->GlobalPosition());
      return aAnimation->GlobalPosition() < bAnimation->GlobalPosition();
    }

    // css::CSSTransitionEvent instances sort next.
    if (auto sorted = CompareStyleOriginatedAnimationEvents<css::CSSTransitionEvent>(a, b))
    {
      return *sorted;
    }

    // css::CSSAnimationEvent instances sort last.
    if (auto sorted = CompareStyleOriginatedAnimationEvents<css::CSSAnimationEvent>(a, b))
    {
      return *sorted;
    }

    return false;
  }

  CSSOMString PseudoElementIdentifierAsString(
    const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept
  {
    if (!pseudoElementIdentifier)
    {
      return {};
    }

    auto withName = [&](utf8_stringview prefix)
    {
      CSSOMString result {prefix};
      result += u8'(';
      result += pseudoElementIdentifier->NameArgument.View();
      result += u8')';
      return result;
    };

    switch (pseudoElementIdentifier->Type)
    {
      case css::PseudoElementType::After:         return u8"::after";
      case css::PseudoElementType::Before:        return u8"::before";
      case css::PseudoElementType::FirstLetter:   return u8"::first-letter";
      case css::PseudoElementType::FirstLine:     return u8"::first-line";
      case css::PseudoElementType::GrammarError:  return u8"::grammar-error";
      case css::PseudoElementType::Highlight:     return withName(u8"::highlight");
      case css::PseudoElementType::Marker:        return u8"::marker";
      case css::PseudoElementType::Selection:     return u8"::selection";
      case css::PseudoElementType::SpellingError: return u8"::spelling-error";
      case css::PseudoElementType::TargetText:    return u8"::target-text";
      case css::PseudoElementType::Checkmark:     return u8"::checkmark";
      case css::PseudoElementType::PickerIcon:    return u8"::picker-icon";
      default:                                    return {};
    }
  }

  Pair<bool, Maybe<css::PseudoElementIdentifier>>
    PseudoElementIdentifierFromString(const CSSOMString &pseudoElement, const Document *document) noexcept
  {
    // https://drafts.csswg.org/web-animations-1/#dom-keyframeeffect-pseudoelement
    if (pseudoElement.empty())
    {
      return {true, null};
    }

    // FIXME: We should always have a document for accurate settings.
    auto parserContext = document ? css::SelectorParserContext {*document} : css::SelectorParserContext {};
    return css::SelectorParser::ParsePseudoElement(pseudoElement, parserContext);
  }

  bool StyleHasDisplayTransition(const css::ComputedStyle &style) noexcept
  {
    if (style.Transitions().IsInitial())
    {
      return false;
    }

    for (const auto &transition : style.Transitions().UsedValues())
    {
      auto result = transition.GetProperty().SwitchOn(
        [&](const css::keywords::All &)
        { return transition.GetBehavior() == css::computed::SingleTransitionBehavior::AllowDiscrete; },
        [&](const css::keywords::None &) { return false; },
        [&](const css::computed::SingleTransitionProperty::UnknownProperty &) { return false; },
        [&](const css::computed::SingleTransitionProperty::SingleProperty &property)
        {
          if (const auto *propertyId = std::get_if<css::PropertyId>(&property.Value);
              propertyId && *propertyId == css::PropertyId::Display)
          {
            return transition.GetBehavior() == css::computed::SingleTransitionBehavior::AllowDiscrete;
          }
          return false;
        });

      if (result)
      {
        return true;
      }
    }

    return false;
  }

  bool
    AnimatablePropertiesContainTransformRelatedProperty(const AnimatableCSSPropertySet &properties) noexcept
  {
    return properties.contains(css::PropertyId::Translate) || properties.contains(css::PropertyId::Scale)
           || properties.contains(css::PropertyId::Rotate) || properties.contains(css::PropertyId::Transform);
  }
}
