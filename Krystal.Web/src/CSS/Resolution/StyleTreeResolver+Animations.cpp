#include "Krystal.Web/Animation/KeyframeEffectStack.hpp"
#include "Krystal.Web/Animation/Timelines/DocumentTimeline.hpp"
#include "Krystal.Web/CSS/Animations/CSSAnimationUpdates.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolver.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollAnimationsQueries.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/CSSTimelineUpdates.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/StyleOriginatedTimelinesController.hpp"
#include "Krystal.Web/CSS/Transitions/CSSTransitionUpdates.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"

namespace krys::web::css
{
  ElementStyleUpdate StyleTreeResolver::CreateAnimatedElementUpdate(
    ResolvedStyle resolvedStyle, const Styleable &styleable, EnumSet<StyleChange> parentChanges,
    const StyleResolutionContext &resolutionContext, IsInDisplayNoneTree isInDisplayNoneTree) noexcept
  {
    auto &element = styleable.Element;
    auto *currentStyle = element.RenderOrDisplayContentsStyle(styleable.PseudoElementIdentifier);

    // Transitions start from the style before this change: the one before the resolution (interleaved layout
    // can apply others meanwhile), or else the starting style.
    // "If an element does not have a before-change style for a given style change event, the starting style
    // is used instead."
    // @see https://drafts.csswg.org/css-transitions-2/#at-ruledef-starting-style
    UniquePtr<ComputedStyle> startingStyle;
    const ComputedStyle *oldStyle = BeforeResolutionStyle(element, styleable.PseudoElementIdentifier);
    if (!oldStyle && !resolvedStyle.Style->Transitions().IsInitial())
    {
      startingStyle = ResolveStartingStyle(resolvedStyle, styleable, resolutionContext);
      oldStyle = startingStyle.get();
    }

    auto unanimatedDisplay = resolvedStyle.Style->Display();
    // Until its anchors are resolved, an anchor-positioned element's style isn't final, so animations wait.
    bool hasUnresolvedAnchorPosition = HasUnresolvedAnchorPosition(styleable);

    // FIXME: Something like this is also needed for viewport units.
    if (currentStyle && GetParent().NeedsUpdateQueryContainerDependentStyle)
    {
      styleable.QueryContainerDidChange();
    }

    // Style-originated animations and timelines are created, updated or cancelled for the new style first,
    // so the keyframe effects applied below include them.
    WeakStyleOriginatedAnimations newStyleOriginatedAnimations;
    if (!hasUnresolvedAnchorPosition)
    {
      auto &newStyle = *resolvedStyle.Style;
      if (oldStyle && (!oldStyle->Transitions().IsInitial() || !newStyle.Transitions().IsInitial()))
      {
        UpdateCSSTransitions(styleable, *oldStyle, newStyle, newStyleOriginatedAnimations);
      }
      if ((oldStyle && computed::HasScrollTimelines(*oldStyle)) || computed::HasScrollTimelines(newStyle))
      {
        UpdateCSSScrollTimelines(styleable, oldStyle, newStyle);
      }
      if ((oldStyle && computed::HasViewTimelines(*oldStyle)) || computed::HasViewTimelines(newStyle))
      {
        UpdateCSSViewTimelines(styleable, oldStyle, newStyle);
      }
      if ((oldStyle && oldStyle->TimelineScope().Type != computed::NameScope::Type::None)
          || newStyle.TimelineScope().Type != computed::NameScope::Type::None)
      {
        element.NodeDocument()
          .EnsureStyleOriginatedTimelinesController()
          .UpdateNamedTimelineMapForTimelineScope(newStyle.TimelineScope(), styleable);
      }
      // Animations after transitions: a transition's after-change style uses the animations as they were in
      // the previous style change event.
      if ((oldStyle && !oldStyle->Animations().IsInitial()) || !newStyle.Animations().IsInitial())
      {
        UpdateCSSAnimations(styleable, oldStyle, newStyle, resolutionContext, newStyleOriginatedAnimations,
                            isInDisplayNoneTree);
      }
    }

    auto [newStyle, animationImpact] = ApplyAnimations(krys::move(resolvedStyle), styleable, oldStyle,
                                                       hasUnresolvedAnchorPosition, resolutionContext);

    // Shared custom property values make comparing inherited styles cheap.
    // FIXME: A more general mechanism.
    if (currentStyle)
    {
      newStyle->DeduplicateCustomProperties(*currentStyle);
    }
    auto changes = currentStyle ? DetermineChanges(*currentStyle, *newStyle)
                                : EnumSet<StyleChange> {StyleChange::Renderer};
    if (element.HasInvalidRenderer() || parentChanges.contains(StyleChange::Renderer))
    {
      changes.Add(StyleChange::Renderer);
    }
    CollectChangedAnchorNames(*newStyle, currentStyle);

    // An element animations don't keep rendered has its style-originated animations cancelled, the new ones
    // silently, as if they hadn't been created.
    auto *effectStack = styleable.GetKeyframeEffectStack();
    bool animationsAffectedDisplay =
      effectStack
      && (unanimatedDisplay != newStyle->Display() || effectStack->ContainsProperty(PropertyId::Display));
    if (!AffectsRenderedSubtree(element, *newStyle) && !animationsAffectedDisplay)
    {
      styleable.CancelStyleOriginatedAnimations(newStyleOriginatedAnimations);
    }
    else if (!newStyleOriginatedAnimations.empty())
    {
      // Animations created during the update were held back from scheduling; the timeline learns of them now.
      if (auto *timeline = _document->ExistingTimeline())
      {
        timeline->StyleOriginatedAnimationsWereCreated();
      }
    }
    if (animationsAffectedDisplay)
    {
      newStyle->SetHasDisplayAffectedByAnimations();
    }

    bool recompositeLayer = animationImpact.contains(AnimationImpact::RequiresRecomposite)
                            || element.StyleResolutionShouldRecompositeLayer();
    // A position change can need the render tree rebuilt from further up, to clean up continuations.
    bool mayNeedRebuildRoot = changes.contains(StyleChange::Renderer)
                              || (currentStyle && currentStyle->Position() != newStyle->Position());
    return {krys::move(newStyle), changes, recompositeLayer, mayNeedRebuildRoot};
  }

  auto StyleTreeResolver::ApplyAnimations(ResolvedStyle resolvedStyle, const Styleable &styleable,
                                          const ComputedStyle *oldStyle, bool hasUnresolvedAnchorPosition,
                                          const StyleResolutionContext &resolutionContext) noexcept
    -> Pair<UniquePtr<ComputedStyle>, EnumSet<AnimationImpact>>
  {
    if (hasUnresolvedAnchorPosition)
    {
      // A transition to `display: none` keeps the old display until it ends. Transitions wait for the anchors
      // here, so the old display is kept by hand meanwhile.
      auto style = krys::move(resolvedStyle.Style);
      if (oldStyle && !oldStyle->Transitions().IsInitial() && oldStyle->Display() != computed::Display::None
          && StyleHasDisplayTransition(*style) && style->Display() == computed::Display::None)
      {
        style->SetDisplay(oldStyle->Display());
      }
      return {krys::move(style), EnumSet<AnimationImpact> {}};
    }

    if (!styleable.HasKeyframeEffects())
    {
      // FIXME: Keep the after-change style in the parent stack instead.
      styleable.SetLastStyleChangeEventStyle(
        ResolveAfterChangeStyleForNonAnimated(resolvedStyle, styleable, resolutionContext));
      styleable.SetHasPropertiesOverridenAfterAnimation(false);
      return {krys::move(resolvedStyle.Style), EnumSet<AnimationImpact> {}};
    }

    // The style before animations is this style change event's, for the next one.
    auto previousEventStyle = styleable.LastStyleChangeEventStyle()
                                ? ComputedStyle::ClonePtr(*styleable.LastStyleChangeEventStyle())
                                : nullptr;
    styleable.SetLastStyleChangeEventStyle(ComputedStyle::ClonePtr(*resolvedStyle.Style));

    AnimatableCSSPropertySet animatedProperties;
    auto animatedStyle = ComputedStyle::ClonePtr(*resolvedStyle.Style);
    auto impact = styleable.ApplyKeyframeEffects(*animatedStyle, animatedProperties, previousEventStyle.get(),
                                                 resolutionContext);
    if (*resolvedStyle.Style == *animatedStyle && impact.empty() && previousEventStyle)
    {
      return {krys::move(resolvedStyle.Style), impact};
    }

    // Declarations can win over animations (`!important` ones, and those transitions are below), and others
    // can depend on animated values: the cascade runs again over the animated style.
    if (resolvedStyle.MatchResult)
    {
      auto &effectStack = *styleable.GetKeyframeEffectStack();
      auto overridden = ApplyCascadeAfterAnimation(
        *animatedStyle, animatedProperties, effectStack.PropertiesAnimatedOnlyByTransitions(),
        *resolvedStyle.MatchResult, styleable.Element, resolutionContext);
      effectStack.CascadeDidOverrideProperties(
        AnimatableCSSPropertySet(overridden.begin(), overridden.end()));
      styleable.SetHasPropertiesOverridenAfterAnimation(!overridden.empty());
    }
    AdjustAnimatedComputedStyle(*animatedStyle,
                                {.ParentStyle = *resolutionContext.ParentStyle,
                                 .ParentBoxStyle = resolutionContext.ParentBoxStyle,
                                 .Element = styleable.PseudoElementIdentifier ? nullptr : &styleable.Element},
                                impact.contains(AnimationImpact::ForcesStackingContext));
    return {krys::move(animatedStyle), impact};
  }

  UniquePtr<ComputedStyle>
    StyleTreeResolver::ResolveStartingStyle(const ResolvedStyle &resolvedStyle, const Styleable &styleable,
                                            const StyleResolutionContext &resolutionContext) noexcept
  {
    if (!resolvedStyle.MatchResult
        || !resolvedStyle.MatchResult->UsedRuleTypes.contains(UsedRuleType::StartingStyle))
    {
      return nullptr;
    }
    // "Starting style inherits from the parent’s after-change style just like after-change style does."
    // The rules are applied again with the @starting-style ones; it's used once, so it isn't cached.
    return ResolveAgainInDifferentContext(
      resolvedStyle, styleable, ParentAfterChangeStyle(styleable, resolutionContext),
      PropertyCascade::StartingStylePropertyTypes(), null, resolutionContext);
  }

  UniquePtr<ComputedStyle> StyleTreeResolver::ResolveAfterChangeStyleForNonAnimated(
    const ResolvedStyle &resolvedStyle, const Styleable &styleable,
    const StyleResolutionContext &resolutionContext) noexcept
  {
    // An element that isn't animated can still have an after-change style unlike its style, when it inherits
    // from a transitioning parent. Only starting styles below use it.
    if (!GetScope().Resolver->UsesStartingStyleRules() || !resolvedStyle.MatchResult
        || styleable.PseudoElementIdentifier || !GetParent().Element
        || !GetParent().Element->LastStyleChangeEventStyle(null))
    {
      return nullptr;
    }
    // "Likewise, define the after-change style as.. and inheriting from the after-change style of the
    // parent."
    return ResolveAgainInDifferentContext(resolvedStyle, styleable,
                                          ParentAfterChangeStyle(styleable, resolutionContext),
                                          PropertyCascade::NormalPropertyTypes(), null, resolutionContext);
  }

  UniquePtr<ComputedStyle> StyleTreeResolver::ResolveAgainInDifferentContext(
    const ResolvedStyle &resolvedStyle, const Styleable &styleable, const ComputedStyle &parentStyle,
    EnumSet<PropertyCascade::PropertyType> properties,
    Maybe<ComputedStyleBuilderPositionTryFallback> &&positionTryFallback,
    const StyleResolutionContext &resolutionContext) noexcept
  {
    krys_debug_assert(resolvedStyle.MatchResult);
    auto style = ComputedStyle::CreatePtr();
    Inheritance::Inherit(*style, parentStyle);
    style->SetPseudoElementIdentifier(resolvedStyle.Style->GetPseudoElementIdentifier());
    style->CopyPseudoElementBitsFrom(*resolvedStyle.Style);

    ComputationInputs inputs {.Document = ShareRefPtr<const web::Document>(_document.get()),
                              .ParentStyle = &parentStyle,
                              .RootElementStyle = resolutionContext.DocumentElementStyle,
                              .Element = ShareRefPtr<const web::Element>(&styleable.Element),
                              .TreeResolutionState = &_treeResolutionState,
                              .PositionTryFallback = krys::move(positionTryFallback)};
    ComputedStyleBuilder {*style, krys::move(inputs), *resolvedStyle.MatchResult, {properties}}
      .ApplyAllProperties();
    if (style->Display() == computed::Display::None)
    {
      return nullptr;
    }
    AdjustComputedStyle(*style,
                        {.ParentStyle = parentStyle,
                         .ParentBoxStyle = resolutionContext.ParentBoxStyle,
                         .Element = styleable.PseudoElementIdentifier ? nullptr : &styleable.Element});
    return style;
  }

  const ComputedStyle &
    StyleTreeResolver::ParentAfterChangeStyle(const Styleable &styleable,
                                              const StyleResolutionContext &resolutionContext) const noexcept
  {
    // A pseudo-element's parent is its element.
    auto *parent = styleable.PseudoElementIdentifier ? &styleable.Element : GetParent().Element;
    if (auto *afterChangeStyle = parent ? parent->LastStyleChangeEventStyle(null) : nullptr)
    {
      return *afterChangeStyle;
    }
    return *resolutionContext.ParentStyle;
  }

  HashSet<AnimatableCSSProperty> StyleTreeResolver::ApplyCascadeAfterAnimation(
    ComputedStyle &animatedStyle, const AnimatableCSSPropertySet &animatedProperties,
    const AnimatableCSSPropertySet &transitioningProperties, const MatchResult &matchResult,
    const web::Element &element, const StyleResolutionContext &resolutionContext) noexcept
  {
    ComputationInputs inputs {.Document = ShareRefPtr<const web::Document>(_document.get()),
                              .ParentStyle = resolutionContext.ParentStyle,
                              .RootElementStyle = resolutionContext.DocumentElementStyle,
                              .Element = ShareRefPtr(&element),
                              .TreeResolutionState = &_treeResolutionState};
    HashSet<AnimatableCSSProperty> animated(animatedProperties.begin(), animatedProperties.end());
    HashSet<AnimatableCSSProperty> transitioning(transitioningProperties.begin(),
                                                 transitioningProperties.end());
    ComputedStyleBuilder builder {animatedStyle, krys::move(inputs),
                                  matchResult,   {PropertyCascade::PropertyType::AfterAnimation},
                                  &animated,     &transitioning};
    builder.ApplyAllProperties();
    return builder.OverriddenAnimatedProperties();
  }
}
