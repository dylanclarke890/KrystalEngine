/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2019 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2012, 2013 Google Inc. All rights reserved.
 * Copyright (C) 2014 Igalia S.L.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Animation/Keyframes/BlendingKeyframes.hpp"
#include "Krystal.Web/CSS/Animations/Computed/Animation.hpp"
#include "Krystal.Web/CSS/Animations/KeyframeRule.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ElementRuleCollector.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/CSS/Easing/Computed/EasingFunction.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/CSS/Properties/PropertyQueries.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/MatchResultCache.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"
#include "Krystal.Web/CSS/Selectors/MutableSelector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/CSS/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"

namespace krys::web::css
{
  class StyleResolver::State
  {
  private:
    const Element *_element {};
    UniquePtr<ComputedStyle> _style;
    const ComputedStyle *_parentStyle {};
    UniquePtr<const ComputedStyle> _ownedParentStyle;
    const ComputedStyle *_rootElementStyle {};
    StyleTreeResolutionState *_treeResolutionState {};

  public:
    State() noexcept = default;

    State(const Element &element, const ComputedStyle *parentStyle, const ComputedStyle *documentElementStyle,
          StyleTreeResolutionState *treeResolutionState, bool isPseudoElement = false) noexcept
        : _element(&element), _parentStyle(parentStyle), _treeResolutionState(treeResolutionState)
    {
      krys_debug_assert(element.IsConnected());

      auto &document = element.NodeDocument();
      auto documentElement = document.DocumentElement();
      if (!documentElement || (documentElement.get() == &element && !isPseudoElement))
      // NOLINTNEXTLINE(bugprone-branch-clone): the fallbacks, in order.
      {
        _rootElementStyle = document.InitialContainingBlockStyle();
      }
      else if (documentElementStyle)
      {
        _rootElementStyle = documentElementStyle;
      }
      else if (auto *documentElementBoxStyle = documentElement->BoxStyle())
      {
        _rootElementStyle = documentElementBoxStyle;
      }
      else
      {
        _rootElementStyle = document.InitialContainingBlockStyle();
      }
    }

    State(State &&) noexcept = default;

    State &operator=(State &&) noexcept = default;

    KRYS_NODISCARD const web::Element *Element() const noexcept
    {
      return _element;
    }

    void SetStyle(UniquePtr<ComputedStyle> style) noexcept
    {
      _style = krys::move(style);
    }

    KRYS_NODISCARD ComputedStyle *Style() const noexcept
    {
      return _style.get();
    }

    KRYS_NODISCARD UniquePtr<ComputedStyle> TakeStyle() noexcept
    {
      return krys::move(_style);
    }

    void SetParentStyle(UniquePtr<ComputedStyle> parentStyle) noexcept
    {
      _ownedParentStyle = krys::move(parentStyle);
      _parentStyle = _ownedParentStyle.get();
    }

    KRYS_NODISCARD const ComputedStyle *ParentStyle() const noexcept
    {
      return _parentStyle;
    }

    KRYS_NODISCARD const ComputedStyle *RootElementStyle() const noexcept
    {
      return _rootElementStyle;
    }

    KRYS_NODISCARD StyleTreeResolutionState *GetTreeResolutionState() const noexcept
    {
      return _treeResolutionState;
    }
  };

  Ref<StyleResolver> StyleResolver::Create(web::Document &document, ScopeType scopeType) noexcept
  {
    return AdoptRef(*new StyleResolver(document, scopeType));
  }

  StyleResolver::StyleResolver(web::Document &document, ScopeType scopeType) noexcept
      : _document(CreateWeakPtr(&document)), _scopeType(scopeType), _ruleSets(*this),
        _matchedDeclarationsCache(*this)
  {
    Initialize();
  }

  void StyleResolver::Initialize() noexcept
  {
    UserAgentStyle::InitDefaultStyleSheet();

    // construct document root element default style. this is needed
    // to evaluate media queries that contain relative constraints, like "screen and (max-width: 10em)"
    // This is here instead of constructor, because when constructor is run,
    // document doesn't have documentElement
    // NOTE: this assumes that element that gets passed to styleForElement -call
    // is always from the document that owns the style selector
    auto *view = Document().View();
    if (view)
    {
      _mediaQueryEvaluator = mq::MediaQueryEvaluator {view->MediaType()};
    }
    else
    {
      _mediaQueryEvaluator = mq::MediaQueryEvaluator {};
    }

    if (auto documentElement = Document().DocumentElement())
    {
      _rootDefaultStyle = StyleForElement(*documentElement, {Document().InitialContainingBlockStyle()},
                                          RuleMatchingBehavior::MatchOnlyUserAgentRules)
                            .Style;
      // Turn off assertion against font lookups during style resolver initialization. We may need root style
      // font for media queries.
      auto &fontSelector = Document().GetFontSelector();
      fontSelector.IncrementIsComputingRootStyleFont();
      _rootDefaultStyle->GetFontCascade().Update(ShareRefPtr<FontSelector>(&fontSelector));
      std::ignore = _rootDefaultStyle->GetFontCascade().PrimaryFont();
      fontSelector.DecrementIsComputingRootStyleFont();
    }

    if (_rootDefaultStyle && view)
    {
      _mediaQueryEvaluator = mq::MediaQueryEvaluator {view->MediaType(), Document(), _rootDefaultStyle.get()};
    }

    _ruleSets.ResetAuthorStyle();
    _ruleSets.ResetUserAgentMediaQueryStyle();
  }

  StyleResolver::~StyleResolver() noexcept = default;

  web::Document &StyleResolver::Document() noexcept
  {
    return *_document;
  }

  const web::Document &StyleResolver::Document() const noexcept
  {
    return *_document;
  }

  void StyleResolver::AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets) noexcept
  {
    _ruleSets.AppendAuthorStyleSheets(styleSheets, _mediaQueryEvaluator);

    if (Document().GetRenderView())
    {
      Document().RenderViewStyle().GetFontCascade().Update(
        ShareRefPtr<FontSelector>(&Document().GetFontSelector()));
    }
  }

  KeyframesRuleMap &StyleResolver::UserAgentKeyframes() noexcept
  {
    static NeverDestroyed<KeyframesRuleMap> keyframes;
    return keyframes;
  }

  void StyleResolver::AddUserAgentKeyframeStyle(Ref<KeyframesRule> &&rule) noexcept
  {
    const auto animationName = rule->Name();
    UserAgentKeyframes().insert_or_assign(animationName, krys::move(rule));
  }

  void StyleResolver::AddKeyframeStyle(Ref<KeyframesRule> &&rule) noexcept
  {
    const auto animationName = rule->Name();
    _keyframesRuleMap.insert_or_assign(animationName, krys::move(rule));
    Document().KeyframesRuleDidChange(animationName.ToString());
  }

  auto StyleResolver::InitializeStateAndStyle(const Element &element, const StyleResolutionContext &context,
                                              UniquePtr<ComputedStyle> &&initialStyle) noexcept -> State
  {
    auto state =
      State {element, context.ParentStyle, context.DocumentElementStyle, context.TreeResolutionState};

    if (initialStyle)
    {
      state.SetStyle(krys::move(initialStyle));
    }
    else if (state.ParentStyle())
    {
      state.SetStyle(ComputedStyle::CreatePtrWithRegisteredInitialValues(
        Document().StyleScope().GetCustomPropertyRegistry()));
      if (&element == Document().DocumentElement().get() && !context.IsSVGUseTreeRoot)
      {
        // Initial values for custom properties are inserted to the document element style. Don't overwrite
        // them.
        Inheritance::InheritIgnoringCustomProperties(*state.Style(), *state.ParentStyle());
      }
      else
      {
        Inheritance::Inherit(*state.Style(), *state.ParentStyle());
      }
    }
    else
    {
      state.SetStyle(DefaultStyleForElement(Document(), &element));
      state.SetParentStyle(ComputedStyle::ClonePtr(*state.Style()));
    }

    // StyleBuilderState::useSVGZoomRulesForLength equivalent
    if (auto *svgElement = DynamicDowncast<SVGElement>(element);
        svgElement && !(Is<SVGSvgElement>(*svgElement) && element.ParentNode()))
    {
      state.Style()->SetUseSVGZoomRulesForLength(true);
    }

    if (css::IsLink(element))
    {
      state.Style()->SetIsLink(true);
    }

    return state;
  }

  StyleBuilderContext StyleResolver::GetBuilderContext(State &state) const noexcept
  {
    return StyleBuilderContext {.Document = ShareRefPtr(&Document()),
                                .ParentStyle = state.ParentStyle(),
                                .RootElementStyle = state.RootElementStyle(),
                                .Element = ShareRefPtr(state.Element()),
                                .TreeResolutionState = state.GetTreeResolutionState()};
  }

  UnadjustedStyle StyleResolver::UnadjustedStyleForElement(Element &element,
                                                           const StyleResolutionContext &context,
                                                           RuleMatchingBehavior matchingBehavior) noexcept
  {
    auto state = InitializeStateAndStyle(element, context);
    auto &style = *state.Style();

    UserAgentStyle::EnsureDefaultStyleSheetsForElement(element);

    ElementRuleCollector collector(element, _ruleSets, context.SelectorMatchingState);
    collector.SetMedium(_mediaQueryEvaluator);

    if (matchingBehavior == RuleMatchingBehavior::MatchOnlyUserAgentRules)
    {
      collector.MatchUARules();
    }
    else
    {
      collector.MatchAllRules(_matchAuthorAndUserStyles,
                              matchingBehavior != RuleMatchingBehavior::MatchAllRulesExcludingSMIL);
    }

    if (collector.MatchedPseudoElements())
    {
      style.SetHasPseudoStyles(collector.MatchedPseudoElements());
    }

    auto elementStyleRelations = CommitRelationsToStyle(style, element, collector.StyleRelations());

    ApplyMatchedProperties(state, collector.GetMatchResult(), PropertyCascade::NormalProperties());

    return {.Style = state.TakeStyle(),
            .Relations = krys::move(elementStyleRelations),
            .MatchResult = collector.ReleaseMatchResult()};
  }

  ResolvedStyle StyleResolver::StyleForElement(Element &element, const StyleResolutionContext &context,
                                               RuleMatchingBehavior matchingBehavior) noexcept
  {
    auto unadjustedStyle = UnadjustedStyleForElement(element, context, matchingBehavior);
    auto &parentStyle = context.ParentStyle ? *context.ParentStyle : ComputedStyle::DefaultStyleSingleton();

    auto style = krys::move(unadjustedStyle.Style);

    AdjustComputedStyle(
      *style, {.ParentStyle = parentStyle, .ParentBoxStyle = context.ParentBoxStyle, .Element = &element});

    return {.Style = krys::move(style),
            .Relations = krys::move(unadjustedStyle.Relations),
            .MatchResult = krys::move(unadjustedStyle.MatchResult)};
  }

  UnadjustedStyle StyleResolver::UnadjustedStyleForCachedMatchResult(Element &element,
                                                                     const StyleResolutionContext &context,
                                                                     CachedMatchResult cachedResult) noexcept
  {
    auto &unadjustedStyle = cachedResult.UnadjustedStyle;

    if (cachedResult.ChangedProperties.IsEmpty())
    {
      // The cached result can be used as-is.
      return krys::move(unadjustedStyle);
    }

    bool applyPartially = !cachedResult.ChangedProperties.Ids.empty();

    auto state =
      InitializeStateAndStyle(element, context, applyPartially ? krys::move(unadjustedStyle.Style) : nullptr);
    if (!applyPartially)
    {
      state.Style()->CopyPseudoElementBitsFrom(*unadjustedStyle.Style);
      CopyRelations(*state.Style(), *unadjustedStyle.Style);
    }

    ApplyMatchedProperties(state, *unadjustedStyle.MatchResult, krys::move(cachedResult.ChangedProperties));

    return {.Style = state.TakeStyle(),
            .Relations = krys::move(unadjustedStyle.Relations),
            .MatchResult = unadjustedStyle.MatchResult};
  }

  UniquePtr<ComputedStyle> StyleResolver::StyleForKeyframe(Element &element,
                                                           const ComputedStyle &elementStyle,
                                                           const StyleResolutionContext &context,
                                                           const KeyframeRule &keyframe,
                                                           BlendingKeyframe &blendingKeyframe) const noexcept
  {
    // Add all the animating properties to the keyframe.
    bool hasRevert = false;
    for (const auto &property : keyframe.Properties())
    {
      auto unresolvedProperty = property.Id();
      // The animation-composition and animation-timing-function within keyframes are special
      // because they are not animated; they just describe the composite operation and timing
      // function between this keyframe and the next.
      if (css::IsLogicalPropertyGroupLogicalProperty(unresolvedProperty))
      {
        blendingKeyframe.SetContainsDirectionAwareProperty(true);
      }
      auto resolvedProperty =
        css::ResolveDirectionAwareProperty(unresolvedProperty, elementStyle.GetWritingMode());
      if (resolvedProperty != PropertyId::AnimationTimingFunction
          && resolvedProperty != PropertyId::AnimationComposition)
      {
        if (const auto *customProperty = property.TryGet<specified::CustomProperty>())
        {
          blendingKeyframe.AddProperty(customProperty->Name);
        }
        else
        {
          blendingKeyframe.AddProperty(resolvedProperty);
        }
      }
      if (property.KeywordId() == KeywordId::Revert)
      {
        hasRevert = true;
      }
    }

    auto state = State(element, nullptr, context.DocumentElementStyle, context.TreeResolutionState,
                       elementStyle.GetPseudoElementIdentifier().has_value());

    state.SetStyle(ComputedStyle::ClonePtr(elementStyle));
    state.SetParentStyle(ComputedStyle::ClonePtr(context.ParentStyle ? *context.ParentStyle : elementStyle));

    ElementRuleCollector collector(element, _ruleSets, context.SelectorMatchingState);

    auto pseudoElementIdentifier = elementStyle.GetPseudoElementIdentifier();
    if (pseudoElementIdentifier)
    {
      collector.SetPseudoElementRequest(PseudoElementRequest {*pseudoElementIdentifier});
    }

    if (hasRevert)
    {
      // In the animation origin, 'revert' rolls back the cascaded value to the user level.
      // Therefore, we need to collect UA and user rules.
      collector.SetMedium(_mediaQueryEvaluator);
      collector.MatchUARules();
      collector.MatchUserRules();
    }
    collector.AddAuthorKeyframeRules(keyframe);
    StyleBuilder builder(*state.Style(), GetBuilderContext(state), collector.GetMatchResult());
    builder.SetIsBuildingKeyframeStyle();
    builder.ApplyAllProperties();

    AdjustComputedStyle(*state.Style(), {.ParentStyle = *state.ParentStyle(),
                                         .Element = !pseudoElementIdentifier ? &element : nullptr});

    return state.TakeStyle();
  }

  bool StyleResolver::IsAnimationNameValid(const CSSOMString &name) const noexcept
  {
    auto atom = CSSOMStringAtom(name);
    return _keyframesRuleMap.contains(atom) || UserAgentKeyframes().contains(atom);
  }

  List<Ref<KeyframeRule>>
    StyleResolver::KeyframeRulesForName(const CSSOMStringAtom &animationName,
                                        const TimingFunction *defaultTimingFunction) const noexcept
  {
    if (animationName.View().empty())
    {
      return {};
    }

    // Check author map first then check user-agent map.
    auto it = _keyframesRuleMap.find(animationName);
    if (it == _keyframesRuleMap.end())
    {
      it = UserAgentKeyframes().find(animationName);
      if (it == UserAgentKeyframes().end())
      {
        return {};
      }
    }

    auto compositeOperationForKeyframe = [](const KeyframeRule &keyframe) -> CompositeOperation
    {
      return KeyframeRuleCompositeOperation(keyframe).value_or(
        ConvertToPlatform(computed::Animation::InitialComposition()));
    };

    auto timingFunctionForKeyframe = [&](const KeyframeRule &keyframe) -> TimingFunction
    {
      if (auto timingFunctionProperty =
            keyframe.Properties().GetProperty(PropertyId::AnimationTimingFunction))
      {
        if (auto timingFunction = CreateTimingFunctionDeprecated(*timingFunctionProperty))
        {
          return krys::move(*timingFunction);
        }
      }
      if (defaultTimingFunction)
      {
        return *defaultTimingFunction;
      }
      return CubicBezierTimingFunction::Ease();
    };

    const auto &keyframes = it->second->Keyframes();

    struct KeyframeUniqueKey
    {
      KeyframeRule::Key Key;
      krys::TimingFunction TimingFunction;
      CompositeOperation CompositeOperation;

      KRYS_NODISCARD bool operator==(const KeyframeUniqueKey &) const noexcept = default;
    };

    auto hasDuplicateKeys = [&]() -> bool
    {
      List<KeyframeUniqueKey> uniqueKeyframeKeys;
      for (const auto &keyframe : keyframes)
      {
        auto compositeOperation = compositeOperationForKeyframe(*keyframe);
        auto timingFunction = timingFunctionForKeyframe(*keyframe);
        for (auto key : keyframe->Keys())
        {
          KeyframeUniqueKey uniqueKey {key, timingFunction, compositeOperation};
          if (std::ranges::find(uniqueKeyframeKeys, uniqueKey) != uniqueKeyframeKeys.end())
          {
            return true;
          }
          uniqueKeyframeKeys.push_back(krys::move(uniqueKey));
        }
      }
      return false;
    }();

    if (!hasDuplicateKeys)
    {
      return keyframes;
    }

    // Merge keyframes with a similar offset and timing function ensuring that merged keyframes
    // move to the end of the list if the offset is a timeline range.
    List<Ref<KeyframeRule>> deduplicatedKeyframes;
    List<Pair<KeyframeUniqueKey, Ref<KeyframeRule>>> keyframesMap;
    for (const auto &originalKeyframe : keyframes)
    {
      auto compositeOperation = compositeOperationForKeyframe(*originalKeyframe);
      auto timingFunction = timingFunctionForKeyframe(*originalKeyframe);
      for (auto key : originalKeyframe->Keys())
      {
        KeyframeUniqueKey uniqueKey {key, timingFunction, compositeOperation};
        auto existing =
          std::ranges::find_if(keyframesMap, [&](const auto &entry) { return entry.first == uniqueKey; });
        if (existing != keyframesMap.end())
        {
          Ref<KeyframeRule> existingStyleRuleKeyframe = existing->second;
          existingStyleRuleKeyframe->MutableProperties().MergeAndOverrideOnConflict(
            originalKeyframe->Properties());
          if (existingStyleRuleKeyframe->Keys()[0].RangeName == KeywordId::Normal)
          {
            continue;
          }
          std::erase_if(deduplicatedKeyframes, [&](const Ref<KeyframeRule> &styleRuleKeyframe)
                        { return &*styleRuleKeyframe == &*existingStyleRuleKeyframe; });
          deduplicatedKeyframes.push_back(existingStyleRuleKeyframe);
        }
        else
        {
          auto styleRuleKeyframe = KeyframeRule::Create(MutableStyleProperties::Create());
          styleRuleKeyframe->SetKey(key);
          styleRuleKeyframe->MutableProperties().MergeAndOverrideOnConflict(originalKeyframe->Properties());
          keyframesMap.emplace_back(krys::move(uniqueKey), styleRuleKeyframe);
          deduplicatedKeyframes.push_back(styleRuleKeyframe);
        }
      }
    }

    return deduplicatedKeyframes;
  }

  bool StyleResolver::KeyframeStylesForAnimation(Element &element, const ComputedStyle &elementStyle,
                                                 const StyleResolutionContext &context,
                                                 BlendingKeyframes &list,
                                                 const TimingFunction *defaultTimingFunction) const noexcept
  {
    list.Clear();

    auto keyframeRules = KeyframeRulesForName(list.KeyframesName(), defaultTimingFunction);
    if (keyframeRules.empty())
    {
      return false;
    }

    // Construct and populate the style for each keyframe.
    for (const auto &keyframeRule : keyframeRules)
    {
      // Add this keyframe style to all the indicated key times
      for (const auto &key : keyframeRule->Keys())
      {
        BlendingKeyframe blendingKeyframe(
          {ConvertKeywordIdToSingleAnimationRangeName(key.RangeName), key.Offset}, nullptr);
        blendingKeyframe.SetStyle(
          StyleForKeyframe(element, elementStyle, context, *keyframeRule, blendingKeyframe));
        if (auto timingFunctionProperty =
              keyframeRule->Properties().GetProperty(PropertyId::AnimationTimingFunction))
        {
          blendingKeyframe.SetTimingFunction(CreateTimingFunctionDeprecated(*timingFunctionProperty));
        }
        if (auto compositeOperation = KeyframeRuleCompositeOperation(*keyframeRule))
        {
          blendingKeyframe.SetCompositeOperation(*compositeOperation);
        }
        list.Insert(krys::move(blendingKeyframe));
        list.UpdatePropertiesMetadata(keyframeRule->Properties());
      }
    }

    return true;
  }

  bool StyleResolver::HasSelectorForId(const CSSOMStringAtom &idValue) const noexcept
  {
    krys_debug_assert(!idValue.View().empty());
    return _ruleSets.Features().IdsInRules.contains(idValue);
  }

  bool StyleResolver::HasSelectorForAttribute(const Element &element,
                                              const CSSOMStringAtom &attributeName) const noexcept
  {
    krys_debug_assert(!attributeName.View().empty());
    if (Is<HTMLElement>(element) && Is<HTMLDocument>(element.NodeDocument()))
    {
      return _ruleSets.Features().AttributeLowercaseLocalNamesInRules.contains(attributeName);
    }
    return _ruleSets.Features().AttributeLocalNamesInRules.contains(attributeName);
  }

  bool StyleResolver::HasViewportDependentMediaQueries() const noexcept
  {
    return _ruleSets.HasViewportDependentMediaQueries();
  }

  Maybe<DynamicMediaQueryEvaluationChanges> StyleResolver::EvaluateDynamicMediaQueries() noexcept
  {
    return _ruleSets.EvaluateDynamicMediaQueryRules(_mediaQueryEvaluator);
  }

  Maybe<ResolvedStyle> StyleResolver::StyleForPseudoElement(Element &element,
                                                            const PseudoElementRequest &pseudoElementRequest,
                                                            const StyleResolutionContext &context) noexcept
  {
    auto state =
      State(element, context.ParentStyle, context.DocumentElementStyle, context.TreeResolutionState, true);

    if (state.ParentStyle())
    {
      state.SetStyle(ComputedStyle::CreatePtrWithRegisteredInitialValues(
        Document().StyleScope().GetCustomPropertyRegistry()));
      Inheritance::Inherit(*state.Style(), *state.ParentStyle());
    }
    else
    {
      state.SetStyle(DefaultStyleForElement(Document(), &element));
      state.SetParentStyle(ComputedStyle::ClonePtr(*state.Style()));
    }

    ElementRuleCollector collector(element, _ruleSets, context.SelectorMatchingState);
    collector.SetPseudoElementRequest(pseudoElementRequest);
    collector.SetMedium(_mediaQueryEvaluator);
    collector.MatchUARules();

    if (_matchAuthorAndUserStyles)
    {
      collector.MatchUserRules();
      collector.MatchAuthorRules();
    }

    krys_debug_assert(!collector.MatchedPseudoElements());

    if (collector.GetMatchResult().IsEmpty())
    {
      return {};
    }

    state.Style()->SetPseudoElementIdentifier(
      Maybe<PseudoElementIdentifier> {pseudoElementRequest.Identifier()});

    ApplyMatchedProperties(state, collector.GetMatchResult(), PropertyCascade::NormalProperties());

    AdjustComputedStyle(*state.Style(),
                        {.ParentStyle = *state.ParentStyle(), .ParentBoxStyle = context.ParentBoxStyle});

    // FIXME: Hide the pseudo-elements of elements with a visibility adjustment, once there are any.

    return ResolvedStyle {state.TakeStyle(), nullptr, collector.ReleaseMatchResult()};
  }

  UniquePtr<ComputedStyle> StyleResolver::DefaultStyleForElement(const web::Document &document,
                                                                 const Element *element) noexcept
  {
    auto style =
      ComputedStyle::CreatePtrWithRegisteredInitialValues(document.StyleScope().GetCustomPropertyRegistry());

    FontCascadeDescription fontDescription;
    fontDescription.Families[0] = generic_font_family_names::StandardFamily();
    fontDescription.SetKeywordSizeFromIdentifier(KeywordId::Medium);

    auto size = FontSizeForKeyword(static_cast<uint32>(KeywordId::Medium), false, document);
    fontDescription.SpecifiedSize = size;
    auto computedFontSize = ComputedFontSizeFromSpecifiedSize(
      size, fontDescription.IsAbsoluteSize, element && Is<SVGElement>(*element), style.get(), document);
    fontDescription.SetComputedSize(computedFontSize.Size, computedFontSize.UsedZoomFactor);

    style->SetFontDescription(krys::move(fontDescription));

    return style;
  }

  List<RefPtr<const StyleRule>> StyleResolver::StyleRulesForElement(const Element *element,
                                                                    uint32 rulesToInclude) noexcept
  {
    return PseudoStyleRulesForElement(element, {}, rulesToInclude);
  }

  List<RefPtr<const StyleRule>>
    StyleResolver::PseudoStyleRulesForElement(const Element *element,
                                              const Maybe<PseudoElementRequest> &pseudoElementIdentifier,
                                              uint32 rulesToInclude) noexcept
  {
    if (!element)
    {
      return {};
    }

    ElementRuleCollector collector(*element, _ruleSets, nullptr, SelectorChecker::Mode::CollectingRules);
    if (pseudoElementIdentifier)
    {
      collector.SetPseudoElementRequest(*pseudoElementIdentifier);
    }
    collector.SetMedium(_mediaQueryEvaluator);
    collector.SetIncludeEmptyRules(rulesToInclude & EmptyCSSRules);

    if (rulesToInclude & UAAndUserCSSRules)
    {
      // First we match rules from the user agent sheet.
      collector.MatchUARules();

      // Now we check user sheet rules.
      if (_matchAuthorAndUserStyles)
      {
        collector.MatchUserRules();
      }
    }

    if (_matchAuthorAndUserStyles && (rulesToInclude & AuthorCSSRules))
    {
      collector.MatchAuthorRules();
    }

    return collector.MatchedRuleList();
  }

  void StyleResolver::InvalidateMatchedDeclarationsCache() noexcept
  {
    _matchedDeclarationsCache.Invalidate();
  }

  void StyleResolver::ClearCachedDeclarationsAffectedByViewportUnits() noexcept
  {
    _matchedDeclarationsCache.ClearEntriesAffectedByViewportUnits();
  }

  void
    StyleResolver::ApplyMatchedProperties(State &state, const MatchResult &matchResult,
                                          PropertyCascade::IncludedProperties &&includedProperties) noexcept
  {
    auto &style = *state.Style();
    auto &parentStyle = *state.ParentStyle();
    auto &element = *state.Element();

    auto cacheHash =
      MatchedDeclarationsCache::ComputeHash(matchResult, parentStyle.InheritedCustomProperties());

    auto cacheResult = _matchedDeclarationsCache.Find(cacheHash, matchResult,
                                                      parentStyle.InheritedCustomProperties(), parentStyle);

    auto hasUsableEntry = cacheResult && MatchedDeclarationsCache::IsCacheable(element, style, parentStyle);
    if (hasUsableEntry)
    {
      auto &cacheEntry = cacheResult->Entry;
      bool inheritedEqual = cacheResult->InheritedEqual;
      // We can build up the style by copying non-inherited properties from an earlier style object built
      // using the same exact style declarations. We then only need to apply the inherited properties, if any,
      // as their values can depend on the element context. This is fast and saves memory by reusing the style
      // data structures.
      style.CopyNonInheritedFrom(*cacheEntry.Style);
      krys_debug_assert(style.Zoom() == css::computed::InitialZoom());

      bool hasExplicitlyInherited = cacheEntry.Style->HasExplicitlyInheritedProperties();
      bool explicitlyInheritedEqual =
        !hasExplicitlyInherited || parentStyle.NonInheritedEqual(*cacheEntry.ParentStyle);

      if (inheritedEqual)
      {
        // If the cache item parent style has identical inherited properties to the current parent style then
        // the resulting style will be identical too. We copy the inherited properties over from the cache and
        // are done.
        Inheritance::Inherit(style, *cacheEntry.Style);
      }

      includedProperties = {};

      if (!inheritedEqual)
      {
        includedProperties.Types.Add(PropertyCascade::PropertyType::Inherited);
      }
      if (!explicitlyInheritedEqual)
      {
        includedProperties.Types.Add(PropertyCascade::PropertyType::ExplicitlyInherited);
      }
      if (!matchResult.NonCacheablePropertyIds.empty())
      {
        includedProperties.Types.Add(PropertyCascade::PropertyType::NonCacheable);
      }

      if (includedProperties.IsEmpty())
      {
        return;
      }
    }

    StyleBuilder builder(style, GetBuilderContext(state), matchResult, krys::move(includedProperties));

    // Top priority properties may affect resolution of high priority ones.
    builder.ApplyTopPriorityProperties();

    // High priority properties may affect resolution of other properties (they are mostly font related).
    builder.ApplyHighPriorityProperties();

    if (cacheResult && !cacheResult->Entry.IsUsableAfterHighPriorityProperties(style))
    {
      // High-priority properties may affect resolution of other properties. Kick out the existing cache entry
      // and try again.
      _matchedDeclarationsCache.Remove(cacheHash);
      ApplyMatchedProperties(state, matchResult, PropertyCascade::NormalProperties());
      return;
    }

    builder.ApplyNonHighPriorityProperties();
    builder.AdjustAfterApplying();

    SetGlobalStateAfterApplyingProperties(builder.State());

    if (((cacheHash && !cacheResult) || (cacheResult && !cacheResult->InheritedEqual))
        && MatchedDeclarationsCache::IsCacheable(element, style, parentStyle))
    {
      _matchedDeclarationsCache.Add(style, parentStyle, cacheHash, matchResult);
    }
  }

  void StyleResolver::SetGlobalStateAfterApplyingProperties(const StyleBuilderState &builderState) noexcept
  {
    // FIXME: This stuff should be somewhere else.
    for (auto &contentAttribute : builderState.RegisteredContentAttributes())
    {
      RuleSets().MutableFeatures().RegisterContentAttribute(contentAttribute);
    }
    if (builderState.Style().UsesViewportUnits())
    {
      Document().SetHasStyleWithViewportUnits();
    }
  }
}
