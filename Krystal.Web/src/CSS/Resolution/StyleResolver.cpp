#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Animation/Keyframes/BlendingKeyframes.hpp"
#include "Krystal.Web/CSS/Animations/Computed/Animation.hpp"
#include "Krystal.Web/CSS/Animations/KeyframeRule.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/AdjustComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Cascade/MatchedDeclarationsCollector.hpp"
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
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "Krystal.Web/CSS/Resolution/TreeScopeStyle.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/SingleAnimationRangeName.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/CSS/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  /// @brief What one element's style is built from and into.
  class StyleResolver::State
  {
  private:
    const web::Element *_element;
    UniquePtr<ComputedStyle> _style;
    const ComputedStyle *_parentStyle;
    UniquePtr<const ComputedStyle> _ownedParentStyle;
    const ComputedStyle *_rootElementStyle;
    StyleTreeResolutionState *_treeResolutionState;

  public:
    State(const web::Element &element, const StyleResolutionContext &context,
          bool isForPseudoElement) noexcept
        : _element(&element), _parentStyle(context.ParentStyle),
          _treeResolutionState(context.TreeResolutionState)
    {
      krys_debug_assert(element.IsConnected());
      // Root-relative units use the document element's style; for the document element itself (though not
      // its pseudo-elements), and before there's one, they use the initial containing block's.
      auto &document = element.NodeDocument();
      auto documentElement = document.DocumentElement();
      const ComputedStyle *rootStyle = nullptr;
      if (documentElement && (documentElement.get() != &element || isForPseudoElement))
      {
        rootStyle = context.DocumentElementStyle ? context.DocumentElementStyle : documentElement->BoxStyle();
      }
      _rootElementStyle = rootStyle ? rootStyle : document.InitialContainingBlockStyle();
    }

    KRYS_NODISCARD const web::Element *Element() const noexcept
    {
      return _element;
    }

    KRYS_NODISCARD ComputedStyle *Style() const noexcept
    {
      return _style.get();
    }

    void SetStyle(UniquePtr<ComputedStyle> style) noexcept
    {
      _style = krys::move(style);
    }

    KRYS_NODISCARD UniquePtr<ComputedStyle> TakeStyle() noexcept
    {
      return krys::move(_style);
    }

    KRYS_NODISCARD const ComputedStyle *ParentStyle() const noexcept
    {
      return _parentStyle;
    }

    void SetParentStyle(UniquePtr<const ComputedStyle> parentStyle) noexcept
    {
      _ownedParentStyle = krys::move(parentStyle);
      _parentStyle = _ownedParentStyle.get();
    }

    KRYS_NODISCARD const ComputedStyle *RootElementStyle() const noexcept
    {
      return _rootElementStyle;
    }

    KRYS_NODISCARD StyleTreeResolutionState *TreeResolutionState() const noexcept
    {
      return _treeResolutionState;
    }
  };

  Ref<StyleResolver> StyleResolver::Create(web::Document &document, ScopeType scopeType) noexcept
  {
    return AdoptRef(*new StyleResolver(document, scopeType));
  }

  StyleResolver::StyleResolver(web::Document &document, ScopeType scopeType) noexcept
      : _document(CreateWeakPtr(&document)), _scopeType(scopeType), _ruleSets(*this)
  {
    // Without a view, there's nothing for media queries to match.
    if (auto *view = document.View())
    {
      _mediaQueryEvaluator = mq::MediaQueryEvaluator {view->MediaType(), document};
    }
    _ruleSets.ResetAuthorRules();
    _ruleSets.ResetUserAgentMediaRules();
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
    // The sheets may have added web fonts, which the view's font can use.
    if (Document().GetRenderView())
    {
      Document().RenderViewStyle().GetFontCascade().Update(
        ShareRefPtr<FontSelector>(&Document().GetFontSelector()));
    }
  }

  bool StyleResolver::MediaQueryResultsChanged() noexcept
  {
    return _ruleSets.MediaQueryResultsChanged(_mediaQueryEvaluator);
  }

  auto StyleResolver::InitialState(const Element &element, const StyleResolutionContext &context,
                                   UniquePtr<ComputedStyle> &&initialStyle) noexcept -> State
  {
    State state {element, context, false};
    if (initialStyle)
    {
      state.SetStyle(krys::move(initialStyle));
    }
    else if (state.ParentStyle())
    {
      state.SetStyle(ComputedStyle::CreatePtrWithRegisteredInitialValues(
        Document().TreeScopeStyle().GetCustomPropertyRegistry()));
      // The document element's style holds the registered custom properties' initial values, so it doesn't
      // inherit custom properties.
      if (&element == Document().DocumentElement().get() && !context.IsSVGUseTreeRoot)
      {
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

    // SVG elements other than an outermost <svg> size lengths without the zoom.
    if (auto *svgElement = DynamicDowncast<SVGElement>(element);
        svgElement && !(Is<SVGSvgElement>(*svgElement) && element.ParentNode()))
    {
      state.Style()->SetUseSVGZoomRulesForLength(true);
    }
    if (IsLink(element))
    {
      state.Style()->SetIsLink(true);
    }
    return state;
  }

  ComputationInputs StyleResolver::InputsFor(State &state) const noexcept
  {
    return {.Document = ShareRefPtr(&Document()),
            .ParentStyle = state.ParentStyle(),
            .RootElementStyle = state.RootElementStyle(),
            .Element = ShareRefPtr(state.Element()),
            .TreeResolutionState = state.TreeResolutionState()};
  }

  ResolvedStyle StyleResolver::UnadjustedStyleForElement(Element &element,
                                                         const StyleResolutionContext &context,
                                                         RuleMatchingBehavior matchingBehavior) noexcept
  {
    auto state = InitialState(element, context);
    auto &style = *state.Style();
    UserAgentRules::Singleton().LoadSheetsFor(element);

    MatchedDeclarationsCollector collector(element, _ruleSets, context.SelectorMatchingState);
    collector.SetMedium(_mediaQueryEvaluator);
    collector.MatchAllRules(true, matchingBehavior != RuleMatchingBehavior::MatchAllRulesExcludingSMIL);
    if (auto pseudoElements = collector.MatchedPseudoElements())
    {
      style.SetHasPseudoStyles(pseudoElements);
    }
    auto relations = CommitRelationsToStyle(style, element, collector.StyleRelations());
    ApplyMatchedProperties(state, collector.GetMatchResult(), PropertyCascade::NormalProperties());
    return {.Style = state.TakeStyle(),
            .Relations = krys::move(relations),
            .MatchResult = collector.ReleaseMatchResult()};
  }

  ResolvedStyle StyleResolver::UnadjustedStyleForCachedMatchResult(Element &element,
                                                                   const StyleResolutionContext &context,
                                                                   CachedMatchResult cachedResult) noexcept
  {
    auto &cached = cachedResult.UnadjustedStyle;
    if (cachedResult.ChangedProperties.IsEmpty())
    {
      return krys::move(cached);
    }

    // With only some properties changed, they're applied over the cached style; otherwise the style is built
    // again from the cached declarations.
    bool applyChangesOnly = !cachedResult.ChangedProperties.Ids.empty();
    auto state = InitialState(element, context, applyChangesOnly ? krys::move(cached.Style) : nullptr);
    if (!applyChangesOnly)
    {
      state.Style()->CopyPseudoElementBitsFrom(*cached.Style);
      CopyRelations(*state.Style(), *cached.Style);
    }
    ApplyMatchedProperties(state, *cached.MatchResult, krys::move(cachedResult.ChangedProperties));
    return {.Style = state.TakeStyle(),
            .Relations = krys::move(cached.Relations),
            .MatchResult = cached.MatchResult};
  }

  ResolvedStyle StyleResolver::StyleForElement(Element &element, const StyleResolutionContext &context,
                                               RuleMatchingBehavior matchingBehavior) noexcept
  {
    auto resolved = UnadjustedStyleForElement(element, context, matchingBehavior);
    AdjustComputedStyle(
      *resolved.Style,
      {.ParentStyle = context.ParentStyle ? *context.ParentStyle : ComputedStyle::DefaultStyleSingleton(),
       .ParentBoxStyle = context.ParentBoxStyle,
       .Element = &element});
    return resolved;
  }

  Maybe<ResolvedStyle> StyleResolver::StyleForPseudoElement(Element &element,
                                                            const PseudoElementRequest &pseudoElementRequest,
                                                            const StyleResolutionContext &context) noexcept
  {
    State state {element, context, true};
    if (state.ParentStyle())
    {
      state.SetStyle(ComputedStyle::CreatePtrWithRegisteredInitialValues(
        Document().TreeScopeStyle().GetCustomPropertyRegistry()));
      Inheritance::Inherit(*state.Style(), *state.ParentStyle());
    }
    else
    {
      state.SetStyle(DefaultStyleForElement(Document(), &element));
      state.SetParentStyle(ComputedStyle::ClonePtr(*state.Style()));
    }

    MatchedDeclarationsCollector collector(element, _ruleSets, context.SelectorMatchingState);
    collector.SetPseudoElementRequest(pseudoElementRequest);
    collector.SetMedium(_mediaQueryEvaluator);
    collector.MatchUserAgentRules();
    collector.MatchAuthorRules();
    krys_debug_assert(!collector.MatchedPseudoElements());
    // A pseudo-element no declarations apply to doesn't exist.
    if (collector.GetMatchResult().IsEmpty())
    {
      return {};
    }

    state.Style()->SetPseudoElementIdentifier(
      Maybe<PseudoElementIdentifier> {pseudoElementRequest.Identifier()});
    ApplyMatchedProperties(state, collector.GetMatchResult(), PropertyCascade::NormalProperties());
    AdjustComputedStyle(*state.Style(),
                        {.ParentStyle = *state.ParentStyle(), .ParentBoxStyle = context.ParentBoxStyle});
    return ResolvedStyle {state.TakeStyle(), nullptr, collector.ReleaseMatchResult()};
  }

  UniquePtr<ComputedStyle> StyleResolver::DefaultStyleForElement(const web::Document &document,
                                                                 const Element *element) noexcept
  {
    auto style = ComputedStyle::CreatePtrWithRegisteredInitialValues(
      document.TreeScopeStyle().GetCustomPropertyRegistry());

    FontCascadeDescription fontDescription;
    fontDescription.Families[0] = generic_font_family_names::StandardFamily();
    fontDescription.SetKeywordSizeFromIdentifier(KeywordId::Medium);
    auto size = FontSizeForKeyword(KeywordId::Medium, false, document);
    fontDescription.SpecifiedSize = size;
    auto computedSize = ComputedFontSizeFromSpecifiedSize(
      size, fontDescription.IsAbsoluteSize, element && Is<SVGElement>(*element), *style, document);
    fontDescription.SetComputedSize(computedSize.Size, computedSize.UsedZoomFactor);
    style->SetFontDescription(krys::move(fontDescription));
    return style;
  }

  List<RefPtr<const StyleRule>>
    StyleResolver::StyleRulesForElement(const Element &element,
                                        const Maybe<PseudoElementRequest> &pseudoElement,
                                        EnumSet<DeclarationOrigin> origins) noexcept
  {
    MatchedDeclarationsCollector collector(element, _ruleSets, nullptr,
                                           SelectorChecker::Mode::CollectingRules);
    if (pseudoElement)
    {
      collector.SetPseudoElementRequest(*pseudoElement);
    }
    collector.SetMedium(_mediaQueryEvaluator);
    if (origins.contains(DeclarationOrigin::UserAgent))
    {
      collector.MatchUserAgentRules();
    }
    if (origins.contains(DeclarationOrigin::Author))
    {
      collector.MatchAuthorRules();
    }
    return collector.MatchedRuleList();
  }

  void StyleResolver::AddKeyframeStyle(Ref<KeyframesRule> &&rule) noexcept
  {
    auto name = rule->Name();
    _keyframesRuleMap.insert_or_assign(name, krys::move(rule));
    Document().KeyframesRuleDidChange(name.ToString());
  }

  bool StyleResolver::IsAnimationNameValid(const CSSOMString &name) const noexcept
  {
    return _keyframesRuleMap.contains(CSSOMStringAtom(name));
  }

  List<Ref<KeyframeRule>>
    StyleResolver::KeyframeRulesForName(const CSSOMStringAtom &animationName,
                                        const TimingFunction *defaultTimingFunction) const noexcept
  {
    auto it = animationName.View().empty() ? _keyframesRuleMap.end() : _keyframesRuleMap.find(animationName);
    if (it == _keyframesRuleMap.end())
    {
      return {};
    }
    const auto &keyframes = it->second->Keyframes();

    // Keyframes for the same offset are one keyframe, whose declarations cascade, unless their timing
    // functions or compositions differ.
    // @see https://drafts.csswg.org/css-animations-2/#keyframes
    struct KeyframeIdentity
    {
      KeyframeRule::Key Key;
      krys::TimingFunction TimingFunction;
      CompositeOperation CompositeOperation;

      KRYS_NODISCARD bool operator==(const KeyframeIdentity &) const noexcept = default;
    };

    auto timingFunctionOf = [&](const KeyframeRule &keyframe) -> TimingFunction
    {
      if (auto property = keyframe.Properties().GetProperty(PropertyId::AnimationTimingFunction))
      {
        if (auto timingFunction = CreateTimingFunctionDeprecated(*property))
        {
          return krys::move(*timingFunction);
        }
      }
      return defaultTimingFunction ? *defaultTimingFunction : CubicBezierTimingFunction::Ease();
    };
    auto compositeOperationOf = [](const KeyframeRule &keyframe)
    {
      return KeyframeRuleCompositeOperation(keyframe).value_or(
        ConvertToPlatform(computed::Animation::InitialComposition()));
    };
    List<Pair<KeyframeIdentity, const KeyframeRule *>> identities;
    for (const auto &keyframe : keyframes)
    {
      auto timingFunction = timingFunctionOf(*keyframe);
      auto compositeOperation = compositeOperationOf(*keyframe);
      for (auto key : keyframe->Keys())
      {
        identities.emplace_back(KeyframeIdentity {key, timingFunction, compositeOperation}, &*keyframe);
      }
    }
    bool hasDuplicates = false;
    for (size_t i = 0; i < identities.size() && !hasDuplicates; ++i)
    {
      hasDuplicates =
        std::ranges::any_of(identities.begin() + static_cast<ptrdiff_t>(i) + 1, identities.end(),
                            [&](const auto &other) { return other.first == identities[i].first; });
    }
    if (!hasDuplicates)
    {
      return keyframes;
    }

    // Each identity gets one keyframe with one key, in the order they first appear; a merged keyframe for a
    // timeline range moves to the last place it appears.
    List<Ref<KeyframeRule>> merged;
    List<Pair<KeyframeIdentity, Ref<KeyframeRule>>> byIdentity;
    for (auto &[identity, keyframe] : identities)
    {
      auto existing =
        std::ranges::find_if(byIdentity, [&](const auto &entry) { return entry.first == identity; });
      if (existing == byIdentity.end())
      {
        auto single = KeyframeRule::Create(MutableStyleProperties::Create());
        single->SetKey(identity.Key);
        single->MutableProperties().MergeAndOverrideOnConflict(keyframe->Properties());
        byIdentity.emplace_back(identity, single);
        merged.push_back(krys::move(single));
        continue;
      }
      Ref<KeyframeRule> single = existing->second;
      single->MutableProperties().MergeAndOverrideOnConflict(keyframe->Properties());
      if (single->Keys()[0].RangeName != KeywordId::Normal)
      {
        std::erase_if(merged, [&](const Ref<KeyframeRule> &other) { return &*other == &*single; });
        merged.push_back(krys::move(single));
      }
    }
    return merged;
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

    for (const auto &keyframeRule : keyframeRules)
    {
      auto timingFunctionProperty =
        keyframeRule->Properties().GetProperty(PropertyId::AnimationTimingFunction);
      auto compositeOperation = KeyframeRuleCompositeOperation(*keyframeRule);
      for (const auto &key : keyframeRule->Keys())
      {
        BlendingKeyframe keyframe({ConvertKeywordIdToSingleAnimationRangeName(key.RangeName), key.Offset},
                                  nullptr);
        keyframe.SetStyle(StyleForKeyframe(element, elementStyle, context, *keyframeRule, keyframe));
        if (timingFunctionProperty)
        {
          keyframe.SetTimingFunction(CreateTimingFunctionDeprecated(*timingFunctionProperty));
        }
        if (compositeOperation)
        {
          keyframe.SetCompositeOperation(*compositeOperation);
        }
        list.Insert(krys::move(keyframe));
        list.UpdatePropertiesMetadata(keyframeRule->Properties());
      }
    }
    return true;
  }

  UniquePtr<ComputedStyle> StyleResolver::StyleForKeyframe(Element &element,
                                                           const ComputedStyle &elementStyle,
                                                           const StyleResolutionContext &context,
                                                           const KeyframeRule &keyframe,
                                                           BlendingKeyframe &blendingKeyframe) const noexcept
  {
    // The keyframe animates the properties it declares, except `animation-timing-function` and
    // `animation-composition`, which describe how it blends towards the next keyframe.
    bool hasRevert = false;
    for (const auto &property : keyframe.Properties())
    {
      auto id = property.Id();
      if (IsLogicalPropertyGroupLogicalProperty(id))
      {
        blendingKeyframe.SetContainsDirectionAwareProperty(true);
      }
      auto physicalId = ResolveDirectionAwareProperty(id, elementStyle.GetWritingMode());
      if (physicalId != PropertyId::AnimationTimingFunction && physicalId != PropertyId::AnimationComposition)
      {
        if (const auto *customProperty = property.TryGet<specified::CustomProperty>())
        {
          blendingKeyframe.AddProperty(customProperty->Name);
        }
        else
        {
          blendingKeyframe.AddProperty(physicalId);
        }
      }
      hasRevert = hasRevert || property.KeywordId() == KeywordId::Revert;
    }

    auto pseudoElementIdentifier = elementStyle.GetPseudoElementIdentifier();
    State state {element,
                 {.ParentStyle = nullptr,
                  .DocumentElementStyle = context.DocumentElementStyle,
                  .TreeResolutionState = context.TreeResolutionState},
                 pseudoElementIdentifier.has_value()};
    state.SetStyle(ComputedStyle::ClonePtr(elementStyle));
    state.SetParentStyle(ComputedStyle::ClonePtr(context.ParentStyle ? *context.ParentStyle : elementStyle));

    MatchedDeclarationsCollector collector(element, _ruleSets, context.SelectorMatchingState);
    if (pseudoElementIdentifier)
    {
      collector.SetPseudoElementRequest(PseudoElementRequest {*pseudoElementIdentifier});
    }
    // `revert` in the animation origin rolls back to the user agent's declarations.
    // @see https://drafts.csswg.org/css-cascade-5/#default
    if (hasRevert)
    {
      collector.SetMedium(_mediaQueryEvaluator);
      collector.MatchUserAgentRules();
    }
    collector.AddAuthorKeyframeRules(keyframe);

    ComputedStyleBuilder builder(*state.Style(), InputsFor(state), collector.GetMatchResult());
    builder.Values().SetIsForKeyframe();
    builder.ApplyAllProperties();
    AdjustComputedStyle(*state.Style(), {.ParentStyle = *state.ParentStyle(),
                                         .Element = pseudoElementIdentifier ? nullptr : &element});
    return state.TakeStyle();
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
    auto &inheritedCustomProperties = parentStyle.InheritedCustomProperties();

    auto hash = MatchedDeclarationsCache::ComputeHash(matchResult, inheritedCustomProperties);
    auto cached = _matchedDeclarationsCache.Find(hash, matchResult, inheritedCustomProperties, parentStyle);
    if (cached && MatchedDeclarationsCache::IsCacheable(element, style, parentStyle))
    {
      // A style built from the same declarations has the same non-inherited values; so does it have the same
      // inherited ones if its parent's are the same. What's left is applied: the inherited properties if the
      // parents differ, the explicitly inherited ones if their non-inherited values differ, and those the
      // cache can't hold.
      auto &entry = cached->Entry;
      style.CopyNonInheritedFrom(*entry.Style);
      krys_debug_assert(style.Zoom() == computed::InitialZoom());
      if (cached->InheritedEqual)
      {
        Inheritance::Inherit(style, *entry.Style);
      }

      includedProperties = {};
      if (!cached->InheritedEqual)
      {
        includedProperties.Types.Add(PropertyCascade::PropertyType::Inherited);
      }
      if (entry.Style->HasExplicitlyInheritedProperties()
          && !parentStyle.NonInheritedEqual(*entry.ParentStyle))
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

    ComputedStyleBuilder builder(style, InputsFor(state), matchResult, krys::move(includedProperties));
    builder.ApplyFirstProperties();
    // The first properties decide how the rest resolve; if they differ from the cached style's, its values
    // don't hold here, so it's dropped and the style built in full.
    if (cached && !cached->Entry.IsUsableAfterFirstProperties(style))
    {
      _matchedDeclarationsCache.Remove(hash);
      ApplyMatchedProperties(state, matchResult, PropertyCascade::NormalProperties());
      return;
    }
    builder.ApplyRemainingProperties();
    NoteDependencies(builder.Context());

    bool isNewToCache = hash && (!cached || !cached->InheritedEqual);
    if (isNewToCache && MatchedDeclarationsCache::IsCacheable(element, style, parentStyle))
    {
      _matchedDeclarationsCache.Add(style, parentStyle, hash, matchResult);
    }
  }

  void StyleResolver::NoteDependencies(const ComputationContext &context) noexcept
  {
    // Changing an attribute `attr()` read restyles the elements whose rules use it.
    for (auto &contentAttribute : context.RegisteredContentAttributes())
    {
      _ruleSets.RegisterContentAttribute(contentAttribute);
    }
    // Resizing the viewport restyles only documents whose styles use viewport units.
    if (context.Style().UsesViewportUnits())
    {
      Document().SetHasStyleWithViewportUnits();
    }
  }
}
