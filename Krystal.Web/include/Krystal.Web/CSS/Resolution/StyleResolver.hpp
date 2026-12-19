#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Animations/KeyframesRule.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/MatchedDeclarationsCache.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/TreeScopeRuleSets.hpp"
#include "Krystal.Web/CSS/Resolution/StyleTreeResolutionState.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorEnums.hpp"

namespace krys
{
  class TimingFunction;
}

namespace krys::web
{
  class BlendingKeyframe;
  class BlendingKeyframes;
  class CSSStyleSheet;
  class Document;
  class Element;

  /// @brief Which declarations an element's style is built from.
  enum class RuleMatchingBehavior : uint8
  {
    MatchAllRules,
    /// @brief All but the declarations SMIL animations add to an SVG element.
    MatchAllRulesExcludingSMIL,
  };
}

namespace krys::web::css
{
  class ComputationContext;
  class ComputedStyle;
  class StyleRule;
  struct CachedMatchResult;
  struct ComputationInputs;
  struct ResolvedStyle;
  struct SelectorMatchingState;

  /// @brief What an element's style is resolved in: the styles around it, and the state of the tree
  /// resolution it's part of.
  struct StyleResolutionContext
  {
    /// @brief The style it inherits from; null for the document's default style.
    const ComputedStyle *ParentStyle;
    /// @brief The style of its nearest ancestor that generates a box, for adjustments that depend on it.
    const ComputedStyle *ParentBoxStyle {nullptr};
    /// @brief The document element's style, for root-relative units, when the element doesn't hold it yet.
    const ComputedStyle *DocumentElementStyle {nullptr};
    css::SelectorMatchingState *SelectorMatchingState {nullptr};
    StyleTreeResolutionState *TreeResolutionState {nullptr};
    /// @brief Whether the element is the root of an SVG `<use>` element's shadow tree, which inherits as the
    /// document element would.
    bool IsSVGUseTreeRoot {false};
  };

  using KeyframesRuleMap = HashMap<CSSOMStringAtom, RefPtr<KeyframesRule>>;

  /// @brief Builds the styles of a document's or a shadow tree's elements: matches its rule sets, cascades
  /// the declarations and computes the values, reusing earlier styles built from the same declarations.
  class StyleResolver : public RefCounted<StyleResolver>, public CanMakeWeakPtr<StyleResolver>
  {
    KRYS_NON_COPY_MOVABLE(StyleResolver);

  public:
    /// @brief Whether the resolver is a document's, or shadow trees' (which share one when their style
    /// sheets are the same).
    enum class ScopeType : bool
    {
      Document,
      ShadowTree,
    };

  private:
    class State;

    WeakPtr<web::Document> _document;
    const ScopeType _scopeType;
    TreeScopeRuleSets _ruleSets;
    KeyframesRuleMap _keyframesRuleMap;
    mq::MediaQueryEvaluator _mediaQueryEvaluator;
    MatchedDeclarationsCache _matchedDeclarationsCache;
    bool _isSharedBetweenShadowTrees {false};

    StyleResolver(web::Document &document, ScopeType scopeType) noexcept;

  public:
    ~StyleResolver() noexcept;

    KRYS_NODISCARD static Ref<StyleResolver> Create(web::Document &document, ScopeType scopeType) noexcept;

    /// @brief @p element's style from its matched declarations, before AdjustComputedStyle.
    KRYS_NODISCARD ResolvedStyle
      UnadjustedStyleForElement(Element &element, const StyleResolutionContext &context,
                                RuleMatchingBehavior = RuleMatchingBehavior::MatchAllRules) noexcept;

    /// @brief @p element's style from declarations matched earlier, applying again only those that changed,
    /// before AdjustComputedStyle.
    KRYS_NODISCARD ResolvedStyle UnadjustedStyleForCachedMatchResult(Element &element,
                                                                     const StyleResolutionContext &context,
                                                                     CachedMatchResult cachedResult) noexcept;

    /// @brief @p element's style.
    KRYS_NODISCARD ResolvedStyle
      StyleForElement(Element &element, const StyleResolutionContext &context,
                      RuleMatchingBehavior = RuleMatchingBehavior::MatchAllRules) noexcept;

    /// @brief The style of @p element's pseudo-element, or nothing if no declarations apply to it.
    KRYS_NODISCARD Maybe<ResolvedStyle>
      StyleForPseudoElement(Element &element, const PseudoElementRequest &pseudoElementRequest,
                            const StyleResolutionContext &context) noexcept;

    KRYS_NODISCARD web::Document &Document() noexcept;

    KRYS_NODISCARD const web::Document &Document() const noexcept;

    KRYS_NODISCARD ScopeType GetScopeType() const noexcept
    {
      return _scopeType;
    }

    void AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets) noexcept;

    KRYS_NODISCARD TreeScopeRuleSets &RuleSets() noexcept
    {
      return _ruleSets;
    }

    KRYS_NODISCARD const TreeScopeRuleSets &RuleSets() const noexcept
    {
      return _ruleSets;
    }

    KRYS_NODISCARD const mq::MediaQueryEvaluator &MediaQueryEvaluator() const noexcept
    {
      return _mediaQueryEvaluator;
    }

    /// @brief Whether a media query that decided which rules the rule sets hold gives another result now.
    KRYS_NODISCARD bool MediaQueryResultsChanged() noexcept;

    /// @brief The style rules that match @p element, or its @p pseudoElement, from @p origins, in cascade
    /// order.
    KRYS_NODISCARD List<RefPtr<const StyleRule>>
      StyleRulesForElement(const Element &element, const Maybe<PseudoElementRequest> &pseudoElement = null,
                           EnumSet<DeclarationOrigin> origins = {DeclarationOrigin::UserAgent,
                                                                 DeclarationOrigin::Author}) noexcept;

    /// @brief Makes @p rule the `@keyframes` rule for its name, replacing an earlier one.
    void AddKeyframeStyle(Ref<KeyframesRule> &&rule) noexcept;

    KRYS_NODISCARD bool IsAnimationNameValid(const CSSOMString &name) const noexcept;

    /// @brief The keyframes of the `@keyframes` rule named @p animationName, with those for the same offset,
    /// timing function and composition merged.
    KRYS_NODISCARD List<Ref<KeyframeRule>>
      KeyframeRulesForName(const CSSOMStringAtom &animationName,
                           const TimingFunction *defaultTimingFunction) const noexcept;

    /// @brief Fills @p list with the keyframes of the `@keyframes` rule it names, each with its style.
    /// @return Whether there's such a rule.
    bool KeyframeStylesForAnimation(Element &element, const ComputedStyle &elementStyle,
                                    const StyleResolutionContext &context, BlendingKeyframes &list,
                                    const TimingFunction *defaultTimingFunction) const noexcept;

    /// @brief The style of @p elementStyle with @p keyframe's declarations applied; adds the properties it
    /// animates to @p blendingKeyframe.
    KRYS_NODISCARD UniquePtr<ComputedStyle>
      StyleForKeyframe(Element &element, const ComputedStyle &elementStyle,
                       const StyleResolutionContext &context, const KeyframeRule &keyframe,
                       BlendingKeyframe &blendingKeyframe) const noexcept;

    /// @brief A style with the initial values and the document's default font (`medium`), for @p element
    /// (which may be null).
    KRYS_NODISCARD static UniquePtr<ComputedStyle> DefaultStyleForElement(const web::Document &document,
                                                                          const Element *element) noexcept;

    KRYS_NODISCARD bool UsesFirstLineRules() const noexcept
    {
      return _ruleSets.Features().UsesFirstLineRules;
    }

    KRYS_NODISCARD bool UsesFirstLetterRules() const noexcept
    {
      return _ruleSets.Features().UsesFirstLetterRules;
    }

    KRYS_NODISCARD bool UsesStartingStyleRules() const noexcept
    {
      return _ruleSets.Features().HasStartingStyleRules;
    }

    void InvalidateMatchedDeclarationsCache() noexcept;

    void ClearCachedDeclarationsAffectedByViewportUnits() noexcept;

    KRYS_NODISCARD bool IsSharedBetweenShadowTrees() const noexcept
    {
      return _isSharedBetweenShadowTrees;
    }

    void SetSharedBetweenShadowTrees() noexcept
    {
      _isSharedBetweenShadowTrees = true;
    }

  private:
    /// @brief The state to build @p element's style in, starting from @p initialStyle, or from what it
    /// inherits.
    KRYS_NODISCARD State InitialState(const Element &element, const StyleResolutionContext &context,
                                      UniquePtr<ComputedStyle> &&initialStyle = {}) noexcept;

    KRYS_NODISCARD ComputationInputs InputsFor(State &state) const noexcept;

    /// @brief Cascades and applies @p matchResult's declarations, copying what it can from a cached style
    /// built from the same ones.
    void ApplyMatchedProperties(State &state, const MatchResult &matchResult,
                                PropertyCascade::IncludedProperties &&includedProperties) noexcept;

    /// @brief Notes what the style just built depends on beyond its declarations: the attributes `attr()`
    /// read, and the viewport.
    void NoteDependencies(const ComputationContext &context) noexcept;
  };
}
