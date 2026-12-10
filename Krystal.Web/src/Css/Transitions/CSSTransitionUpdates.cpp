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

#include "Krystal.Web/Css/Transitions/CSSTransitionUpdates.hpp"
#include "Krystal.Web/Animation/KeyframeEffect.hpp"
#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Animation/WebAnimationUtilities.hpp"
#include "Krystal.Web/Css/Animations/CSSAnimation.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/Transitions/ChangedAnimatableProperties.hpp"
#include "Krystal.Web/Css/Transitions/CSSTransition.hpp"
#include "Krystal.Web/Css/Values/Interpolation/Interpolation.hpp"
#include "Krystal.Web/Html/EventLoop/EventLoop.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/StyleCustomPropertyData.hpp"

namespace krys::web::css
{
  namespace
  {
    KeyframeEffect *KeyframeEffectForElementAndProperty(const Styleable &styleable,
                                                        const AnimatableCSSProperty &property) noexcept
    {
      if (auto *keyframeEffectStack = styleable.GetKeyframeEffectStack())
      {
        const auto &effects = keyframeEffectStack->SortedEffects();
        for (auto it = effects.rbegin(); it != effects.rend(); ++it)
        {
          if ((*it)->AnimatesProperty(property))
          {
            return it->get();
          }
        }
      }
      return nullptr;
    }

    bool PropertyInStyleMatchesValueForTransitionInMap(const AnimatableCSSProperty &property,
                                                       const RenderStyle &style,
                                                       AnimatableCSSPropertyToTransitionMap &transitions,
                                                       const Document &document) noexcept
    {
      auto it = transitions.find(property);
      if (it != transitions.end())
      {
        if (css::lerp::Equals(property, style, it->second->TargetStyle(), document))
        {
          return true;
        }
      }
      return false;
    }

    bool TransitionMatchesProperty(const css::computed::Transition &transition,
                                   const AnimatableCSSProperty &property, const RenderStyle &style) noexcept
    {
      if (transition.IsPropertyFilled())
      {
        return false;
      }

      return transition.GetProperty().SwitchOn(
        [&](const css::keywords::All &) { return true; }, [&](const css::keywords::None &) { return false; },
        [&](const css::computed::SingleTransitionProperty::UnknownProperty &) { return false; },
        [&](const css::computed::SingleTransitionProperty::SingleProperty &singleProperty)
        {
          return krys::SwitchOn(
            singleProperty.Value,
            [&](css::PropertyId propertyId)
            {
              const auto *propertyIdToMatch = std::get_if<css::PropertyId>(&property);
              if (!propertyIdToMatch)
              {
                return false;
              }
              auto resolvedPropertyId =
                css::ResolveDirectionAwareProperty(propertyId, style.GetWritingMode());
              if (resolvedPropertyId == *propertyIdToMatch)
              {
                return true;
              }
              for (auto longhand : css::ShorthandForProperty(resolvedPropertyId))
              {
                auto resolvedLonghand = css::ResolveDirectionAwareProperty(longhand, style.GetWritingMode());
                if (resolvedLonghand == *propertyIdToMatch)
                {
                  return true;
                }
              }
              return false;
            },
            [&](const CSSOMStringAtom &customProperty)
            {
              const auto *customPropertyToMatch = std::get_if<CSSOMStringAtom>(&property);
              return customPropertyToMatch && *customPropertyToMatch == customProperty;
            });
        });
    }

    void CompileTransitionPropertiesInStyle(const RenderStyle &style,
                                            CSSPropertiesBitSet &transitionProperties,
                                            HashSet<CSSOMStringAtom> &transitionCustomProperties,
                                            bool &transitionPropertiesContainAll) noexcept
    {
      const auto &transitions = style.Transitions();
      if (transitions.IsInitial())
      {
        // If we don't have any transitions in the map, this means that the initial value "all 0s" was set.
        transitionPropertiesContainAll = true;
        return;
      }

      for (const auto &transition : transitions.UsedValues())
      {
        transition.GetProperty().SwitchOn(
          [&](const css::keywords::All &) { transitionPropertiesContainAll = true; },
          [&](const css::keywords::None &)
          {
            // Do nothing.
          },
          [&](const css::computed::SingleTransitionProperty::UnknownProperty &)
          {
            // Do nothing.
          },
          [&](const css::computed::SingleTransitionProperty::SingleProperty &property)
          {
            krys::SwitchOn(
              property.Value,
              [&](css::PropertyId propertyId)
              {
                auto resolvedPropertyId =
                  css::ResolveDirectionAwareProperty(propertyId, style.GetWritingMode());
                if (css::IsShorthand(resolvedPropertyId))
                {
                  for (auto longhand : css::ShorthandForProperty(resolvedPropertyId))
                  {
                    transitionProperties.Set(longhand);
                  }
                }
                else if (resolvedPropertyId != css::PropertyId::Invalid)
                {
                  transitionProperties.Set(resolvedPropertyId);
                }
              },
              [&](const CSSOMStringAtom &customProperty)
              { transitionCustomProperties.insert(customProperty); });
          });
      }
    }

    void UpdateCSSTransitionsForStyleableAndProperty(
      const Styleable &styleable, const AnimatableCSSProperty &property, const RenderStyle &currentStyle,
      const RenderStyle &newStyle, const Seconds generationTime,
      WeakStyleOriginatedAnimations &newStyleOriginatedAnimations) noexcept
    {
      auto *keyframeEffect = KeyframeEffectForElementAndProperty(styleable, property);
      auto *animation = keyframeEffect ? keyframeEffect->Animation() : nullptr;

      bool isDeclarative = false;
      if (auto *styleOriginatedAnimation = DynamicDowncast<css::StyleOriginatedAnimation>(animation))
      {
        if (auto owningElement = styleOriginatedAnimation->OwningElement())
        {
          isDeclarative = *owningElement == styleable;
        }
      }

      if (animation && !isDeclarative)
      {
        return;
      }

      auto &document = styleable.Element.NodeDocument();

      auto hasMatchingTransitionProperty = false;
      auto matchingTransitionDuration = 0.0;
      Maybe<css::computed::Transition> matchingTransition;
      if (const auto &transitions = newStyle.Transitions(); !transitions.IsInitial())
      {
        for (const auto &transition : transitions.UsedValues())
        {
          if (TransitionMatchesProperty(transition, property, newStyle))
          {
            hasMatchingTransitionProperty = true;
            matchingTransition = transition;
            matchingTransitionDuration =
              std::max(0.0, static_cast<double>(matchingTransition->GetDuration().Value))
              + matchingTransition->GetDelay().Value;
          }
        }
      }
      else
      {
        // If we don't have any transitions in the map, this means that the initial value "all 0s" was set and
        // thus all properties match.
        hasMatchingTransitionProperty = true;
      }

      // https://drafts.csswg.org/css-transitions-1/#before-change-style
      // Define the before-change style as the computed values of all properties on the element as of the
      // previous style change event, except with any styles derived from declarative animations such as CSS
      // Transitions, CSS Animations, and SMIL Animations updated to the current time.
      auto beforeChangeStyle = [&]() -> RenderStyle
      {
        if (auto *lastStyleChangeEventStyle = styleable.LastStyleChangeEventStyle())
        {
          auto style = RenderStyle::Clone(*lastStyleChangeEventStyle);
          if (auto *keyframeEffectStack = styleable.GetKeyframeEffectStack())
          {
            for (const auto &effect : keyframeEffectStack->SortedEffects())
            {
              if (effect->AnimatesProperty(property))
              {
                Ref protectedEffect = ShareRef(*effect);
                (void)protectedEffect->Apply(style, {nullptr});
              }
            }
          }
          return style;
        }
        return RenderStyle::Clone(currentStyle);
      }();

      // https://drafts.csswg.org/css-transitions-1/#after-change-style
      // Likewise, define the after-change style as the computed values of all properties on the element based
      // on the information known at the start of that style change event, but using the computed values of
      // the animation-* properties from the before-change style, excluding any styles from CSS Transitions in
      // the computation, and inheriting from the after-change style of the parent. Note that this means the
      // after-change style does not differ from the before-change style due to newly created or canceled CSS
      // Animations.
      auto afterChangeStyle = [&]() -> RenderStyle
      {
        if (animation && Is<css::CSSAnimation>(*animation) && animation->IsRelevant())
        {
          auto animatedStyle = RenderStyle::Clone(newStyle);
          (void)animation->Resolve(animatedStyle, {nullptr});
          return animatedStyle;
        }
        return RenderStyle::Clone(newStyle);
      }();

      auto allowsDiscreteTransitions =
        matchingTransition
        && matchingTransition->GetBehavior() == css::computed::TransitionBehavior::AllowDiscrete;
      auto propertyCanBeInterpolated =
        [&](const AnimatableCSSProperty &property, const RenderStyle &a, const RenderStyle &b)
      {
        return allowsDiscreteTransitions || css::lerp::CanInterpolate(property, a, b, document);
      };

      auto createCSSTransition = [&](const RenderStyle &oldStyle, Seconds delay, Seconds duration,
                                     const RenderStyle &reversingAdjustedStartStyle,
                                     double reversingShorteningFactor)
      {
        auto cssTransition = css::CSSTransition::Create(
          styleable, property, generationTime, *matchingTransition, oldStyle, afterChangeStyle, delay,
          duration, reversingAdjustedStartStyle, reversingShorteningFactor);
        newStyleOriginatedAnimations.push_back(
          CreateWeakPtr<css::StyleOriginatedAnimation>(cssTransition.get()));
        styleable.EnsureRunningTransitionsByProperty().insert_or_assign(property, krys::move(cssTransition));
      };

      bool hasRunningTransition = styleable.HasRunningTransitionForProperty(property);
      if (!hasRunningTransition && hasMatchingTransitionProperty && matchingTransitionDuration > 0
          && !css::lerp::Equals(property, beforeChangeStyle, afterChangeStyle, document)
          && propertyCanBeInterpolated(property, beforeChangeStyle, afterChangeStyle)
          && !PropertyInStyleMatchesValueForTransitionInMap(
            property, afterChangeStyle, styleable.EnsureCompletedTransitionsByProperty(), document))
      {
        // 1. If all of the following are true:
        //   - the element does not have a running transition for the property,
        //   - the before-change style is different from and can be interpolated with the after-change style
        //   for
        //     that property,
        //   - the element does not have a completed transition for the property or the end value of the
        //   completed
        //     transition is different from the after-change style for the property,
        //   - there is a matching transition-property value, and
        //   - the combined duration is greater than 0s,

        // then implementations must remove the completed transition (if present) from the set of completed
        // transitions
        styleable.EnsureCompletedTransitionsByProperty().erase(property);

        // and start a transition whose:
        //   - start time is the time of the style change event plus the matching transition delay,
        //   - end time is the start time plus the matching transition duration,
        //   - start value is the value of the transitioning property in the before-change style,
        //   - end value is the value of the transitioning property in the after-change style,
        //   - reversing-adjusted start value is the same as the start value, and
        //   - reversing shortening factor is 1.
        krys_debug_assert(matchingTransition);
        auto delay = Seconds {matchingTransition->GetDelay().Value};
        auto duration = Seconds {matchingTransition->GetDuration().Value};
        const auto &reversingAdjustedStartStyle = beforeChangeStyle;
        auto reversingShorteningFactor = 1;
        createCSSTransition(beforeChangeStyle, delay, duration, reversingAdjustedStartStyle,
                            reversingShorteningFactor);
        krys_debug_assert(styleable.HasRunningTransitionForProperty(property));
        hasRunningTransition = true;
      }
      else if (styleable.HasCompletedTransitionForProperty(property)
               && !PropertyInStyleMatchesValueForTransitionInMap(
                 property, afterChangeStyle, styleable.EnsureCompletedTransitionsByProperty(), document))
      {
        // 2. Otherwise, if the element has a completed transition for the property and the end value of the
        //    completed transition is different from the after-change style for the property, then
        //    implementations must remove the completed transition from the set of completed transitions.
        styleable.EnsureCompletedTransitionsByProperty().erase(property);
      }

      if (!hasMatchingTransitionProperty)
      {
        // 3. If the element has a running transition or completed transition for the property, and there is
        //    not a matching transition-property value, then implementations must cancel the running
        //    transition or remove the completed transition from the set of completed transitions.
        if (hasRunningTransition)
        {
          auto &runningTransitions = styleable.EnsureRunningTransitionsByProperty();
          auto it = runningTransitions.find(property);
          Ref runningTransition = krys::move(it->second);
          runningTransitions.erase(it);
          runningTransition->CancelFromStyle();
        }
        else if (styleable.HasCompletedTransitionForProperty(property))
        {
          styleable.EnsureCompletedTransitionsByProperty().erase(property);
        }
        return;
      }

      krys_debug_assert(hasMatchingTransitionProperty);

      if (hasRunningTransition
          && !PropertyInStyleMatchesValueForTransitionInMap(
            property, afterChangeStyle, styleable.EnsureRunningTransitionsByProperty(), document))
      {
        auto &runningTransitions = styleable.EnsureRunningTransitionsByProperty();
        auto it = runningTransitions.find(property);
        Ref previouslyRunningTransition = krys::move(it->second);
        runningTransitions.erase(it);

        auto previouslyRunningTransitionCurrentStyle = [&]
        {
          if (auto *lastStyleChangeEventStyle = styleable.LastStyleChangeEventStyle())
          {
            auto style = RenderStyle::Clone(*lastStyleChangeEventStyle);
            krys_debug_assert(previouslyRunningTransition->GetKeyframeEffect());
            Ref protectedEffect = ShareRef(*previouslyRunningTransition->GetKeyframeEffect());
            (void)protectedEffect->Apply(style, {nullptr});
            return style;
          }
          return RenderStyle::Clone(currentStyle);
        }();

        // 4. If the element has a running transition for the property, there is a matching
        //    transition-property value, and the end value of the running transition is not equal to the value
        //    of the property in the after-change style, then:
        if (css::lerp::Equals(property, previouslyRunningTransitionCurrentStyle, afterChangeStyle, document)
            || !propertyCanBeInterpolated(property, currentStyle, afterChangeStyle))
        // NOLINTNEXTLINE(bugprone-branch-clone): the spec's steps, in order.
        {
          // 1. If the current value of the property in the running transition is equal to the value of the
          //    property in the after-change style, or if these two values cannot be interpolated, then
          //    implementations must cancel the running transition.
          previouslyRunningTransition->CancelFromStyle();
        }
        else if (matchingTransitionDuration <= 0.0
                 || !propertyCanBeInterpolated(property, previouslyRunningTransitionCurrentStyle,
                                               afterChangeStyle))
        {
          // 2. Otherwise, if the combined duration is less than or equal to 0s, or if the current value of
          //    the property in the running transition cannot be interpolated with the value of the property
          //    in the after-change style, then implementations must cancel the running transition.
          previouslyRunningTransition->CancelFromStyle();
        }
        else if (css::lerp::Equals(property, previouslyRunningTransition->ReversingAdjustedStartStyle(),
                                   afterChangeStyle, document))
        {
          // 3. Otherwise, if the reversing-adjusted start value of the running transition is the same as the
          //    value of the property in the after-change style (see the section on reversing of transitions
          //    for why these case exists), implementations must cancel the running transition and start a new
          //    transition whose:
          //   - reversing-adjusted start value is the end value of the running transition,
          //   - reversing shortening factor is the absolute value, clamped to the range [0, 1], of the sum
          //   of:
          //       1. the output of the timing function of the old transition at the time of the style change
          //          event, times the reversing shortening factor of the old transition
          //       2. 1 minus the reversing shortening factor of the old transition.
          //   - start time is the time of the style change event plus:
          //       1. if the matching transition delay is nonnegative, the matching transition delay, or
          //       2. if the matching transition delay is negative, the product of the new transition’s
          //       reversing
          //          shortening factor and the matching transition delay,
          //   - end time is the start time plus the product of the matching transition duration and the new
          //     transition’s reversing shortening factor,
          //   - start value is the current value of the property in the running transition,
          //   - end value is the value of the property in the after-change style
          krys_debug_assert(matchingTransition);
          auto reversingAdjustedStartStyle = RenderStyle::Clone(previouslyRunningTransition->TargetStyle());
          double transformedProgress = 1;
          if (auto *effect = previouslyRunningTransition->Effect())
          {
            if (auto computedTimingProgress = effect->GetComputedTimingIgnoringPendingStyle().Progress)
            {
              transformedProgress = *computedTimingProgress;
            }
          }
          auto reversingShorteningFactor = std::max(
            std::min(((transformedProgress * previouslyRunningTransition->ReversingShorteningFactor())
                      + (1 - previouslyRunningTransition->ReversingShorteningFactor())),
                     1.0),
            0.0);
          auto delay = matchingTransition->GetDelay().Value < 0
                         ? Seconds {matchingTransition->GetDelay().Value} * reversingShorteningFactor
                         : Seconds {matchingTransition->GetDelay().Value};
          auto duration = Seconds {matchingTransition->GetDuration().Value} * reversingShorteningFactor;

          previouslyRunningTransition->CancelFromStyle();
          createCSSTransition(beforeChangeStyle, delay, duration, reversingAdjustedStartStyle,
                              reversingShorteningFactor);
        }
        else
        {
          // 4. Otherwise, implementations must cancel the running transition and start a new transition
          // whose:
          //   - start time is the time of the style change event plus the matching transition delay,
          //   - end time is the start time plus the matching transition duration,
          //   - start value is the current value of the property in the running transition,
          //   - end value is the value of the property in the after-change style,
          //   - reversing-adjusted start value is the same as the start value, and
          //   - reversing shortening factor is 1.
          krys_debug_assert(matchingTransition);
          auto delay = Seconds {matchingTransition->GetDelay().Value};
          auto duration = Seconds {matchingTransition->GetDuration().Value};
          const auto &reversingAdjustedStartStyle = currentStyle;
          auto reversingShorteningFactor = 1;
          previouslyRunningTransition->CancelFromStyle();
          createCSSTransition(previouslyRunningTransitionCurrentStyle, delay, duration,
                              reversingAdjustedStartStyle, reversingShorteningFactor);
        }
      }
    }
  }

  void UpdateCSSTransitions(const Styleable &styleable, const RenderStyle &currentStyle,
                            const RenderStyle &newStyle,
                            WeakStyleOriginatedAnimations &newStyleOriginatedAnimations) noexcept
  {
    // In case &styleable element previous had "display: none" we can stop considering transitions altogether.
    if (currentStyle.Display() == css::computed::Display::None)
    {
      return;
    }

    // In case &styleable element is newly getting a "display: none" we need to cancel all of its transitions
    // and disregard new ones, unless it will transition the "display" property itself.
    if (currentStyle.HasTransitions() && currentStyle.Display() != css::computed::Display::None
        && newStyle.Display() == css::computed::Display::None && !StyleHasDisplayTransition(newStyle))
    {
      if (styleable.HasRunningTransitions())
      {
        auto runningTransitions = styleable.EnsureRunningTransitionsByProperty();
        for (const auto &[property, transition] : runningTransitions)
        {
          transition->CancelFromStyle();
        }
      }
      return;
    }

    // Section 3 "Starting of transitions" from the CSS Transitions Level 1 specification.
    // https://drafts.csswg.org/css-transitions-1/#starting

    auto generationTime = Seconds {html::EventLoop::Current().Now()};

    // First, let's compile the list of all CSS properties found in the current style and the after-change
    // style.
    bool transitionPropertiesContainAll = false;
    CSSPropertiesBitSet transitionProperties;
    HashSet<CSSOMStringAtom> transitionCustomProperties;
    CompileTransitionPropertiesInStyle(currentStyle, transitionProperties, transitionCustomProperties,
                                       transitionPropertiesContainAll);
    CompileTransitionPropertiesInStyle(newStyle, transitionProperties, transitionCustomProperties,
                                       transitionPropertiesContainAll);

    if (transitionPropertiesContainAll)
    {
      auto addProperty = [&](const AnimatableCSSProperty &property)
      {
        if (const auto *propertyId = std::get_if<css::PropertyId>(&property))
        {
          if (css::IsShorthand(*propertyId))
          {
            for (auto longhand : css::ShorthandForProperty(*propertyId))
            {
              transitionProperties.Set(longhand);
            }
          }
          else if (*propertyId != css::PropertyId::Invalid)
          {
            transitionProperties.Set(*propertyId);
          }
        }
      };

      const RenderStyle *targetStyle = &currentStyle;
      if (auto *lastStyleChangeEventStyle = styleable.LastStyleChangeEventStyle())
      {
        targetStyle = lastStyleChangeEventStyle;
      }

      ConservativelyCollectChangedAnimatableProperties(*targetStyle, newStyle, transitionProperties);

      // When we have keyframeEffectStack, it can affect on properties. So we just add them.
      if (auto *keyframeEffectStack = styleable.GetKeyframeEffectStack())
      {
        for (const auto &effect : keyframeEffectStack->SortedEffects())
        {
          for (const auto &property : effect->AnimatedProperties())
          {
            addProperty(property);
          }
          if (auto *transition = DynamicDowncast<css::CSSTransition>(effect->Animation()))
          {
            addProperty(transition->Property());
          }
        }
      }

      if (auto *properties =
            styleable.Element.RunningTransitionsByProperty(styleable.PseudoElementIdentifier))
      {
        for (const auto &[property, transition] : *properties)
        {
          addProperty(property);
        }
      }

      if (auto *properties =
            styleable.Element.CompletedTransitionsByProperty(styleable.PseudoElementIdentifier))
      {
        for (const auto &[property, transition] : *properties)
        {
          addProperty(property);
        }
      }

      auto gatherAnimatableCustomProperties = [&](const CustomPropertyData &customPropertyData)
      {
        if (!customPropertyData.MayHaveAnimatableProperties())
        {
          return;
        }

        customPropertyData.ForEach(
          [&](const auto &customPropertyAndValuePair)
          {
            const auto &[customProperty, customPropertyValue] = customPropertyAndValuePair;
            if (customPropertyValue->IsAnimatable())
            {
              transitionCustomProperties.insert(customProperty);
            }
            return IterationStatus::Continue;
          });
      };

      gatherAnimatableCustomProperties(currentStyle.InheritedCustomProperties());
      gatherAnimatableCustomProperties(currentStyle.NonInheritedCustomProperties());
      gatherAnimatableCustomProperties(newStyle.InheritedCustomProperties());
      gatherAnimatableCustomProperties(newStyle.NonInheritedCustomProperties());
    }

    for (size_t index = 0; index < transitionProperties.Properties.size(); ++index)
    {
      if (!transitionProperties.Properties.test(index))
      {
        continue;
      }

      auto propertyId = static_cast<css::PropertyId>(index);
      if (css::IsShorthand(propertyId))
      {
        continue;
      }

      UpdateCSSTransitionsForStyleableAndProperty(styleable, propertyId, currentStyle, newStyle,
                                                  generationTime, newStyleOriginatedAnimations);
    }

    for (const auto &customProperty : transitionCustomProperties)
    {
      UpdateCSSTransitionsForStyleableAndProperty(styleable, customProperty, currentStyle, newStyle,
                                                  generationTime, newStyleOriginatedAnimations);
    }
  }
}
