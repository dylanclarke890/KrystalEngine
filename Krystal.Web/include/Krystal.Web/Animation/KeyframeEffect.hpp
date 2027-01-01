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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/CompositeOperation.hpp"
#include "Krystal.Web/Animation/AnimationEffect.hpp"
#include "Krystal.Web/Animation/KeyframeEffectOptions.hpp"
#include "Krystal.Web/Animation/Keyframes/BlendingKeyframes.hpp"
#include "Krystal.Web/Animation/Keyframes/CompositeOperationOrAuto.hpp"
#include "Krystal.Web/Animation/Keyframes/KeyframeInput.hpp"
#include "Krystal.Web/Animation/Keyframes/KeyframeInterpolation.hpp"
#include "Krystal.Web/Animation/Timelines/TimelineRangeOffset.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/CSS/Resolution/Styleable.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationClient.hpp"
#include "Krystal.Web/Graphics/Blending/IterationCompositeOperation.hpp"

namespace krys::web::css
{
  struct StyleResolutionContext;
  struct Styleable;
}

namespace krys::web
{
  class FragmentLayers;
  class Document;
  class Element;
  struct GraphicsLayerAnimation;
  class ViewTimeline;

  /// @brief An animation effect that animates properties of an element, or of one of its pseudo-elements,
  /// through keyframes.
  /// @see https://drafts.csswg.org/web-animations-1/#keyframe-effects
  class KeyframeEffect final : public AnimationEffect, public css::lerp::Client, public KeyframeInterpolation
  {
  public:
    using KeyframeOffset = web::KeyframeOffset;
    using BasePropertyIndexedKeyframe = web::BasePropertyIndexedKeyframe;
    using BaseKeyframe = web::BaseKeyframe;
    using InputKeyframe = web::InputKeyframe;
    using InputPropertyIndexedKeyframes = web::InputPropertyIndexedKeyframes;
    using KeyframesInput = web::KeyframesInput;

    struct PropertyAndValues
    {
      css::PropertyId Property;
      CSSOMStringAtom CustomProperty;
      List<DOMString> Values;
    };

    struct KeyframeLikeObject
    {
      BasePropertyIndexedKeyframe BaseProperties;
      List<PropertyAndValues> PropertiesAndValues;
    };

    struct BaseComputedKeyframe : BaseKeyframe
    {
      /// @brief Null for a keyframe in a named timeline range when the timeline has no such range (it isn't a
      /// view timeline), whose keyframe is then ignored.
      Maybe<double> ComputedOffset {0.0};
    };

    /// @brief A keyframe as `getKeyframes()` returns it: its properties' values as CSS text.
    struct ComputedKeyframe : BaseComputedKeyframe
    {
      HashMap<css::PropertyId, DOMString> StyleStrings;
      HashMap<CSSOMStringAtom, DOMString> CustomStyleStrings;
    };

    struct ParsedKeyframe : ComputedKeyframe
    {
      krys::TimingFunction TimingFunction;
      Ref<css::MutableStyleProperties> Style;

      ParsedKeyframe() noexcept;

      ~ParsedKeyframe() noexcept;

      ParsedKeyframe(ParsedKeyframe &&) noexcept;

      ParsedKeyframe &operator=(ParsedKeyframe &&) noexcept;
    };

    enum class RecomputationReason : uint8
    {
      LogicalPropertyChange,
      Other,
    };

    enum class Accelerated : bool
    {
      No,
      Yes,
    };

  private:
    enum class AcceleratedAction : uint8
    {
      Play,
      Pause,
      UpdateProperties,
      TransformChange,
      Stop,
    };

    enum class AcceleratedPropertiesState : uint8
    {
      None,
      Some,
      All,
    };

    enum class RunningAccelerated : uint8
    {
      NotStarted,
      Yes,
      Prevented,
      Failed,
    };

    /// @brief Tells the effect stack when the effect's ability to run accelerated changed in its scope.
    class CanBeAcceleratedMutationScope
    {
      KRYS_NON_COPYABLE(CanBeAcceleratedMutationScope);

    private:
      KeyframeEffect *_effect;
      bool _couldOriginallyPreventAcceleration;

    public:
      explicit CanBeAcceleratedMutationScope(KeyframeEffect *effect) noexcept;

      ~CanBeAcceleratedMutationScope() noexcept;
    };

    WeakPtr<web::Document> _document;
    BlendingKeyframes _blendingKeyframes;
    List<ParsedKeyframe> _parsedKeyframes;
    AnimatableCSSPropertySet _animatedProperties;
    AnimatableCSSPropertySet _acceleratedProperties;
    AnimatableCSSPropertySet _acceleratedPropertiesWithImplicitKeyframe;
    List<AcceleratedAction> _pendingAcceleratedActions;
    RefPtr<Element> _target;
    Maybe<css::PseudoElementIdentifier> _pseudoElementIdentifier;
    WebAnimationType _animationType {WebAnimationType::WebAnimation};
    web::IterationCompositeOperation _iterationCompositeOperation {web::IterationCompositeOperation::Replace};
    krys::CompositeOperation _compositeOperation {krys::CompositeOperation::Replace};
    AnimationEffectPhase _phaseAtLastApplication {AnimationEffectPhase::Idle};
    AcceleratedAction _lastRecordedAcceleratedAction {AcceleratedAction::Stop};
    AcceleratedPropertiesState _acceleratedPropertiesState {AcceleratedPropertiesState::None};
    RunningAccelerated _runningAccelerated {RunningAccelerated::NotStarted};
    uint32 _transformFunctionListsMatchPrefix {0};
    bool _needsForcedLayout {false};
    bool _triggersStackingContext {false};
    bool _inTargetEffectStack {false};
    bool _someKeyframesUseLinearTimingFunctionWithPoints {false};
    bool _someKeyframesUseStepsTimingFunction {false};
    bool _hasImplicitKeyframeForAcceleratedProperty {false};
    bool _hasKeyframeComposingAcceleratedProperty {false};
    bool _hasAcceleratedPropertyOverriddenByCascadeProperty {false};
    bool _hasReferenceFilter {false};
    bool _animatesSizeAndSizeDependentTransform {false};
    bool _isAssociatedWithProgressBasedTimeline {false};
    bool _needsComputedKeyframeOffsetsUpdate {false};

    KeyframeEffect(Element *target,
                   const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept;

  public:
    ~KeyframeEffect() noexcept override;

    /// @brief The `KeyframeEffect(target, keyframes, options)` constructor.
    /// @param options A duration in milliseconds, or the effect's options.
    /// @return A `TypeError` if the keyframes or the timing are invalid, or a `SyntaxError` if the
    /// pseudo-element selector is.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-keyframeeffect-keyframeeffect
    KRYS_NODISCARD static ExceptionOr<Ref<KeyframeEffect>>
      Create(web::Document &document, Element *target, KeyframesInput &&keyframes,
             Maybe<Variant<double, KeyframeEffectOptions>> options = null) noexcept;

    /// @brief The `KeyframeEffect(source)` constructor: a copy of @p source.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-keyframeeffect-keyframeeffect-source
    KRYS_NODISCARD static Ref<KeyframeEffect> Create(Ref<KeyframeEffect> source) noexcept;

    KRYS_NODISCARD static Ref<KeyframeEffect>
      Create(const Element &target,
             const Maybe<css::PseudoElementIdentifier> &pseudoElementIdentifier) noexcept;

    KRYS_NODISCARD const List<ParsedKeyframe> &ParsedKeyframes() const noexcept
    {
      return _parsedKeyframes;
    }

    KRYS_NODISCARD Element *Target() const noexcept
    {
      return _target.get();
    }

    void SetTarget(RefPtr<Element> newTarget) noexcept;

    KRYS_NODISCARD bool TargetsPseudoElement() const noexcept;

    KRYS_NODISCARD CSSOMString PseudoElement() const noexcept;

    /// @return A `SyntaxError` if @p pseudoElement isn't a pseudo-element selector.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-keyframeeffect-pseudoelement
    ExceptionOr<void> SetPseudoElement(const CSSOMString &pseudoElement) noexcept;

    KRYS_NODISCARD Maybe<css::Styleable> TargetStyleable() const noexcept;

    /// @see https://drafts.csswg.org/web-animations-1/#dom-keyframeeffect-getkeyframes
    KRYS_NODISCARD List<ComputedKeyframe> GetKeyframes() noexcept;

    /// @brief Replaces the keyframes, as `setKeyframes()` does: a CSS animation's then no longer follow its
    /// `@keyframes` rule.
    /// @see https://drafts.csswg.org/web-animations-1/#dom-keyframeeffect-setkeyframes
    ExceptionOr<void> SetKeyframes(web::Document &document, KeyframesInput keyframesInput) noexcept;

    ExceptionOr<void> SetKeyframesWithoutOverridingStyle(web::Document &document,
                                                         KeyframesInput keyframesInput) noexcept;

    KRYS_NODISCARD web::IterationCompositeOperation IterationComposite() const noexcept
    {
      return _iterationCompositeOperation;
    }

    void SetIterationComposite(web::IterationCompositeOperation iterationCompositeOperation) noexcept;

    KRYS_NODISCARD krys::CompositeOperation CompositeIgnoringPendingStyle() const noexcept
    {
      return _compositeOperation;
    }

    void SetCompositeWithoutOverridingStyle(krys::CompositeOperation compositeOperation) noexcept;

    /// @brief The composite operation, as `composite` gives it: the style of a style-originated animation is
    /// brought up to date first.
    KRYS_NODISCARD krys::CompositeOperation Composite() const noexcept;

    /// @brief Sets the composite operation, as `composite` does: a CSS animation's then no longer follows its
    /// style.
    void SetComposite(krys::CompositeOperation compositeOperation) noexcept;

    /// @brief Applies the effect at the animation's current time to @p targetStyle.
    EnumSet<AnimationImpact> Apply(css::ComputedStyle &targetStyle,
                                   const css::StyleResolutionContext &resolutionContext,
                                   EndpointInclusiveActiveInterval endpointInclusiveActiveInterval =
                                     EndpointInclusiveActiveInterval::No) noexcept;

    /// @brief Applies the effect at the animation's current time to @p animatedStyle, creating it from the
    /// target's style if it's null.
    void GetAnimatedStyle(UniquePtr<css::ComputedStyle> &animatedStyle) noexcept;

    /// @brief Invalidates the target's style.
    void Invalidate() noexcept;

    /// @brief Recomputes the keyframes at the next opportunity if they animate @p customProperty, whose
    /// registration (and so its initial value or inheritance) changed.
    void CustomPropertyRegistrationDidChange(const CSSOMStringAtom &customProperty) noexcept;

    void AnimationRelevancyDidChange() noexcept;

    /// @brief Recomputes the keyframes when the unanimated style changed in a way their resolution depends
    /// on.
    Maybe<RecomputationReason>
      RecomputeKeyframesIfNecessary(const css::ComputedStyle *previousUnanimatedStyle,
                                    const css::ComputedStyle &unanimatedStyle,
                                    const css::StyleResolutionContext &resolutionContext) noexcept;

    void WillChangeRenderer() noexcept;

    /// @brief Clears the keyframes, so they're computed again when the effect is next applied.
    void RecomputeKeyframesAtNextOpportunity() noexcept;

    KRYS_NODISCARD web::Document *Document() const noexcept final;

    KRYS_NODISCARD RenderElement *Renderer() const noexcept final;

    KRYS_NODISCARD LayoutSize BoxSize() const noexcept final;

    KRYS_NODISCARD const css::ComputedStyle &CurrentStyle() const noexcept final;

    KRYS_NODISCARD Maybe<uint32> TransformFunctionListPrefix() const noexcept override;

    KRYS_NODISCARD bool TriggersStackingContext() const noexcept
    {
      return _triggersStackingContext;
    }

    /// @brief Computes the keyframes of a CSS transition (from @p oldStyle to @p newStyle) or a CSS
    /// animation.
    void ComputeStyleOriginatedAnimationBlendingKeyframes(
      const css::ComputedStyle *oldStyle, const css::ComputedStyle &newStyle,
      const css::StyleResolutionContext &resolutionContext) noexcept;

    KRYS_NODISCARD const BlendingKeyframes &GetBlendingKeyframes() const noexcept
    {
      return _blendingKeyframes;
    }

    KRYS_NODISCARD const AnimatableCSSPropertySet &AnimatedProperties() noexcept;

    KRYS_NODISCARD bool AnimatesProperty(const AnimatableCSSProperty &property) const noexcept;

    KRYS_NODISCARD bool
      IsCurrentlyAffectingProperty(css::PropertyId property,
                                   Accelerated accelerated = Accelerated::No) const noexcept;

    KRYS_NODISCARD bool IsRunningAcceleratedAnimationForProperty(css::PropertyId property) const noexcept;

    KRYS_NODISCARD bool IsRunningAcceleratedTransformRelatedAnimation() const noexcept;

    void ApplyPendingAcceleratedActions() noexcept;

    void ApplyPendingAcceleratedActionsOrUpdateTimingProperties() noexcept;

    KRYS_NODISCARD bool IsRunningAccelerated() const noexcept;

    // FIXME: These ignore the fact that some timing functions can prevent acceleration.
    KRYS_NODISCARD bool IsAboutToRunAccelerated() const noexcept
    {
      return _acceleratedPropertiesState != AcceleratedPropertiesState::None
             && _lastRecordedAcceleratedAction != AcceleratedAction::Stop;
    }

    KRYS_NODISCARD const AnimatableCSSPropertySet &AcceleratedProperties() const noexcept
    {
      return _acceleratedProperties;
    }

    KRYS_NODISCARD const AnimatableCSSPropertySet &AcceleratedPropertiesWithImplicitKeyframe() const noexcept
    {
      return _acceleratedPropertiesWithImplicitKeyframe;
    }

    KRYS_NODISCARD bool CanBeAccelerated() const noexcept;

    KRYS_NODISCARD bool AccelerationWasPrevented() const noexcept
    {
      return _runningAccelerated == RunningAccelerated::Prevented;
    }

    KRYS_NODISCARD bool PreventsAcceleration() const noexcept;

    void EffectStackNoLongerPreventsAcceleration() noexcept;

    void EffectStackNoLongerAllowsAcceleration() noexcept;

    void EffectStackNoLongerAllowsAccelerationDuringAcceleratedActionApplication() noexcept;

    /// @brief Has the page run it, if a layer does, until one starts to again.
    void StopRunningOnLayer() noexcept;

    void LastStyleChangeEventStyleDidChange(const css::ComputedStyle *previousStyle,
                                            const css::ComputedStyle *currentStyle) noexcept;

    void AcceleratedPropertiesOverriddenByCascadeDidChange() noexcept;

    void TransformRelatedPropertyDidChange() noexcept;

    /// @brief Lays out the document when the keyframes depend on the target's size, before accelerated
    /// actions are applied.
    bool ForceLayoutIfNeeded() noexcept;

    /// @brief Grows @p bounds to cover each keyframe's transform of them.
    /// @return False if a keyframe's transform isn't affine or can't be decomposed.
    KRYS_NODISCARD bool ComputeExtentOfTransformAnimation(LayoutRect &bounds) const noexcept;

    KRYS_NODISCARD bool RequiresPseudoElement() const noexcept;

    void WasAddedToEffectStack() noexcept;

    void WasRemovedFromEffectStack() noexcept;

    KRYS_NODISCARD WebAnimationType AnimationType() const noexcept
    {
      return _animationType;
    }

    /// @see https://drafts.csswg.org/web-animations-1/#animation-property-name-to-idl-attribute-name
    KRYS_NODISCARD static DOMString PropertyIdToIDLAttributeName(css::PropertyId property) noexcept;

  private:
    void CopyPropertiesFromSource(const Ref<KeyframeEffect> &source) noexcept;

    /// @see https://drafts.csswg.org/web-animations-1/#processing-a-keyframes-argument
    ExceptionOr<void> ProcessKeyframes(web::Document &document, KeyframesInput keyframesInput) noexcept;

    void UpdateBlendingKeyframes(css::ComputedStyle &elementStyle,
                                 const css::StyleResolutionContext &resolutionContext) noexcept;

    void AddPendingAcceleratedAction(AcceleratedAction action) noexcept;

    /// @brief The layers of the page's box layout, if it's what's drawn and there are any.
    KRYS_NODISCARD FragmentLayers *LayersOfBoxLayout() const noexcept;

    /// @brief Whether the target has a layer that can run it.
    KRYS_NODISCARD bool HasLayer() const noexcept;

    /// @brief Has that run @p keyframes from @p timeOffset seconds in.
    KRYS_NODISCARD bool StartOnLayer(double timeOffset, const BlendingKeyframes &keyframes) noexcept;

    void PauseOnLayer(double timeOffset) noexcept;

    void FinishOnLayer() noexcept;

    KRYS_NODISCARD bool IsCompletelyAccelerated() const noexcept
    {
      return _acceleratedPropertiesState == AcceleratedPropertiesState::All;
    }

    void UpdateAcceleratedActions() noexcept;

    KRYS_NODISCARD GraphicsLayerAnimation BackingAnimationForCompositedRenderer() noexcept;

    void ComputeAcceleratedPropertiesState() noexcept;

    void ComputeHasImplicitKeyframeForAcceleratedProperty() noexcept;

    void ComputeHasKeyframeComposingAcceleratedProperty() noexcept;

    void ComputeHasAcceleratedPropertyOverriddenByCascadeProperty() noexcept;

    void ComputeHasReferenceFilter() noexcept;

    void ComputeHasSizeDependentTransform() noexcept;

    void ComputedNeedsForcedLayout() noexcept;

    void AnalyzeAcceleratedProperties() noexcept;

    void CheckForMatchingTransformFunctionLists() noexcept;

    void AbilityToBeAcceleratedDidChange() noexcept;

    void UpdateAcceleratedAnimationIfNecessary() noexcept;

    void UpdateIsAssociatedWithProgressBasedTimeline() noexcept;

    KRYS_NODISCARD bool AnimatesMotionPath() const noexcept;

    void UpdateEffectStackMembership() noexcept;

    void DidChangeTargetStyleable(const Maybe<css::Styleable> &previousTargetStyleable) noexcept;

    void SetAnimatedPropertiesInStyle(css::ComputedStyle &targetStyle,
                                      const ComputedEffectTiming &computedTiming) const noexcept;

    KRYS_NODISCARD const krys::TimingFunction *TimingFunctionForKeyframeAtIndex(size_t index) const noexcept;

    KRYS_NODISCARD const krys::TimingFunction *
      TimingFunctionForBlendingKeyframe(const BlendingKeyframe &keyframe) const noexcept;

    void ComputeStackingContextImpact() noexcept;

    void ComputeSomeKeyframesUseStepsOrLinearTimingFunctionWithPoints() noexcept;

    void ClearBlendingKeyframes() noexcept;

    void ComputeCSSAnimationBlendingKeyframes(const css::ComputedStyle &unanimatedStyle,
                                              const css::StyleResolutionContext &resolutionContext) noexcept;

    void ComputeCSSTransitionBlendingKeyframes(const css::ComputedStyle &oldStyle,
                                               const css::ComputedStyle &newStyle) noexcept;

    void SetBlendingKeyframes(BlendingKeyframes &&blendingKeyframes) noexcept;

    // AnimationEffect
    KRYS_NODISCARD bool IsKeyframeEffect() const noexcept final
    {
      return true;
    }

    void AnimationDidTick() noexcept final;

    void AnimationDidChangeTimingProperties() noexcept final;

    void AnimationWasCanceled() noexcept final;

    void AnimationSuspensionStateDidChange(bool animationIsSuspended) noexcept final;

    void AnimationPlaybackRateDidChange() noexcept final;

    void AnimationTimelineDidChange() noexcept final;

    void AnimationProgressBasedTimelineSourceDidChangeMetrics(
      const css::computed::SingleAnimationRange &animationAttachmentRange) noexcept final;

    void SetAnimation(WebAnimation *animation) noexcept final;

    /// @brief The animation's view timeline, if it has one and it's active.
    KRYS_NODISCARD RefPtr<const ViewTimeline> ActiveViewTimeline() const noexcept;

    void UpdateComputedKeyframeOffsetsIfNeeded() noexcept;

    KRYS_NODISCARD Seconds TimeToNextTick(const BasicEffectTiming &timing) noexcept final;

    KRYS_NODISCARD bool TicksContinuouslyWhileActive() const noexcept final;

    KRYS_NODISCARD Maybe<double> ProgressUntilNextStep(double iterationProgress) const noexcept final;

    KRYS_NODISCARD bool PreventsAnimationReadiness() const noexcept final;

    // KeyframeInterpolation
    KRYS_NODISCARD krys::CompositeOperation CompositeOperation() const noexcept final
    {
      return _compositeOperation;
    }

    KRYS_NODISCARD web::IterationCompositeOperation IterationCompositeOperation() const noexcept final
    {
      return _iterationCompositeOperation;
    }

    KRYS_NODISCARD const KeyframeInterpolation::Keyframe &KeyframeAtIndex(size_t index) const noexcept final;

    KRYS_NODISCARD size_t NumberOfKeyframes() const noexcept final
    {
      return _blendingKeyframes.Size();
    }

    KRYS_NODISCARD const krys::TimingFunction *
      TimingFunctionForKeyframe(const KeyframeInterpolation::Keyframe &keyframe) const noexcept final;

    KRYS_NODISCARD bool
      IsPropertyAdditiveOrCumulative(KeyframeInterpolation::Property property) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_ANIMATION_EFFECT(krys::web::KeyframeEffect, IsKeyframeEffect())
