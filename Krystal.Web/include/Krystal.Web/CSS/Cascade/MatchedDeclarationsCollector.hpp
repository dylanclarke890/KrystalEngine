#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/Pseudo/PropertyAllowlist.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/StyleRelations.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorChecker.hpp"
#include "Krystal.Web/CSS/Shadow/TreeContext.hpp"
#include <limits>

namespace krys::web::css
{
  class KeyframeRule;
  class StyleRule;
  class StyleSheetContents;
}

namespace krys::web::css::mq
{
  class MediaQueryEvaluator;
}

namespace krys::web
{
  class ContainerNode;
  class Element;
}

namespace krys::web::css
{
  enum class DeclarationOrigin : uint8;
  struct MatchRequest;
  class TreeScopeRuleSets;
  struct SelectorMatchingState;

  /// @brief A matched rule's place in the cascade within its origin, with the fields in the order the cascade
  /// compares them.
  /// @see https://drafts.csswg.org/css-cascade-6/#cascade-sort
  struct CascadeSortKey
  {
    /// @brief The shadow-including context the rule is from; for normal declarations, the outer context
    /// wins, so the lower ordinal.
    TreeContext Context;
    CascadeLayerPriority LayerPriority;
    uint32 Specificity {0};
    /// @brief The hops from the element to its scoping root; the fewest wins.
    uint32 ScopeProximity {std::numeric_limits<uint32>::max()};
    /// @brief Which of the origin's rule sets the rule is from, as the user agent has several.
    uint8 RuleSetIndex {0};
    /// @brief The order of appearance within the rule set.
    uint32 Position {0};

    /// @brief Whether this key comes before @p other in cascade order, so a declaration with it loses to one
    /// with @p other.
    KRYS_NODISCARD bool operator<(const CascadeSortKey &other) const noexcept;
  };

  struct MatchedRule
  {
    const css::RuleEntry *Entry {nullptr};
    CascadeSortKey Key;
  };

  /// @brief Finds the rules that match an element (or one of its pseudo-elements) in the rule sets that can
  /// style it: its tree's, the shadow tree it hosts (`:host`), those of the slots it's assigned to
  /// (`::slotted()`) and those of the trees its parts are exposed to (`::part()`).
  ///
  /// It's used in one of three ways, chosen by its mode:
  /// - Resolving style: `MatchAllRules()`, or `MatchUserAgentRules()` and `MatchAuthorRules()`, then
  ///   `GetMatchResult()`, the declarations of each origin in cascade order.
  /// - Collecting rules (`SelectorChecker::Mode::CollectingRules`): the same, then `MatchedRuleList()`.
  /// - Invalidation (`SelectorChecker::Mode::StyleInvalidation`): `MatchesAnyAuthorRules()`, which stops at
  ///   the first match.
  class MatchedDeclarationsCollector
  {
    KRYS_NON_COPYABLE(MatchedDeclarationsCollector);

    struct ScopingRoot
    {
      RefPtr<const ContainerNode> Root;
      uint32 Proximity {std::numeric_limits<uint32>::max()};
    };

    using ScopingRoots = SmallList<ScopingRoot, 2>;

  private:
    const Ref<const web::Element> _element;
    Ref<const RuleSet> _authorStyle;
    RefPtr<const RuleSet> _userAgentMediaQueryStyle;
    SelectorMatchingState *_selectorMatchingState;
    const SelectorChecker::Mode _mode {SelectorChecker::Mode::ResolvingStyle};
    bool _isPrintStyle {false};
    Maybe<PseudoElementRequest> _pseudoElementRequest;

    SmallList<MatchedRule, 64> _matchedRules;
    /// @brief How many of the sorted matched rules are in the result already.
    size_t _transferredRuleCount {0};
    /// @brief The implicit scoping roots of each style sheet with `@scope` rules without `<scope-start>`.
    mutable HashMap<const StyleSheetContents *, ScopingRoots> _implicitScopingRoots;

    // Output.
    List<RefPtr<const StyleRule>> _matchedRuleList;
    Ref<MatchResult> _result;
    StyleRelationList _styleRelations;
    EnumSet<css::PseudoElementType> _matchedPseudoElements;

  public:
    MatchedDeclarationsCollector(const web::Element &element, const TreeScopeRuleSets &ruleSets,
                                 SelectorMatchingState *selectorMatchingState,
                                 SelectorChecker::Mode mode = SelectorChecker::Mode::ResolvingStyle) noexcept;

    /// @brief Matches author rules from @p authorStyle only, for invalidation rule sets.
    MatchedDeclarationsCollector(const web::Element &element, const RuleSet &authorStyle,
                                 SelectorMatchingState *selectorMatchingState,
                                 SelectorChecker::Mode mode = SelectorChecker::Mode::ResolvingStyle) noexcept;

    ~MatchedDeclarationsCollector() noexcept;

    void SetPseudoElementRequest(const Maybe<PseudoElementRequest> &request) noexcept
    {
      _pseudoElementRequest = request;
    }

    /// @brief Uses the user agent rules for @p medium's media type.
    void SetMedium(const mq::MediaQueryEvaluator &medium) noexcept;

    /// @brief Matches the user agent rules, the element-attached styles and, with @p matchAuthorStyles, the
    /// author rules, with the inline style placed between the rules of the element's own tree and those of
    /// the trees it's in a shadow tree of.
    void MatchAllRules(bool matchAuthorStyles, bool includeSMILProperties) noexcept;

    void MatchUserAgentRules() noexcept;

    void MatchAuthorRules() noexcept;

    KRYS_NODISCARD bool MatchesAnyAuthorRules() noexcept;

    KRYS_NODISCARD const MatchResult &GetMatchResult() const noexcept;

    KRYS_NODISCARD Ref<MatchResult> ReleaseMatchResult() noexcept;

    KRYS_NODISCARD const List<RefPtr<const StyleRule>> &MatchedRuleList() const noexcept;

    KRYS_NODISCARD EnumSet<css::PseudoElementType> MatchedPseudoElements() const noexcept
    {
      return _matchedPseudoElements;
    }

    KRYS_NODISCARD const StyleRelationList &StyleRelations() const noexcept
    {
      return _styleRelations;
    }

    /// @brief Uses @p keyframe's declarations as the author ones, to resolve a keyframe's style.
    void AddAuthorKeyframeRules(const KeyframeRule &keyframe) noexcept;

  private:
    KRYS_NODISCARD const web::Element &Element() const noexcept
    {
      return *_element;
    }

    KRYS_NODISCARD bool StopsAtFirstMatch() const noexcept
    {
      return _mode == SelectorChecker::Mode::StyleInvalidation;
    }

    KRYS_NODISCARD bool HasStoppedAtFirstMatch() const noexcept
    {
      return StopsAtFirstMatch() && !_matchedRules.empty();
    }

    void ClearMatchedRules() noexcept;

    /// @brief Collects the author rules from every tree that can style the element.
    void CollectAuthorRules() noexcept;

    void CollectUserAgentRules(const RuleSet &rules, uint8 ruleSetIndex) noexcept;

    void CollectHostRules() noexcept;

    void CollectSlottedRules() noexcept;

    void CollectPartRules() noexcept;

    void CollectUserAgentPartRulesFromHost() noexcept;

    /// @brief Collects the rules of @p request's rule set in the buckets the element can match.
    void CollectFromRuleSet(const MatchRequest &request) noexcept;

    void CollectUserAgentPartRules(const MatchRequest &request) noexcept;

    void CollectFromList(const RuleSet::RuleEntryList *rules, const MatchRequest &request) noexcept;

    /// @brief Whether the selector of @p entry matches, with @p scopingRoot as `:scope`, setting
    /// @p specificity.
    KRYS_NODISCARD bool SelectorMatches(const RuleEntry &entry, uint32 &specificity, TreeContext context,
                                        const ScopingRoot *scopingRoot) noexcept;

    KRYS_NODISCARD bool ContainerQueriesMatch(const RuleEntry &entry,
                                              const MatchRequest &request) const noexcept;

    /// @brief The roots of the `@scope` rules around @p entry the element is in scope of, or none if it's out
    /// of scope of one; an empty list without `@scope` rules.
    KRYS_NODISCARD Maybe<ScopingRoots> ScopingRootsFor(const RuleEntry &entry,
                                                       const MatchRequest &request) const noexcept;

    /// @brief The element's inclusive ancestors matching @p scopeStart, within one of @p outerRoots if any.
    KRYS_NODISCARD ScopingRoots
      ExplicitScopingRoots(const SelectorList &scopeStart, const ScopingRoots &outerRoots,
                           const SelectorChecker::CheckingContext &context) const noexcept;

    /// @brief The scoping roots of `@scope` rules without `<scope-start>` in the sheet of @p rule.
    KRYS_NODISCARD const ScopingRoots &ImplicitScopingRoots(const ScopeRule &rule) const noexcept;

    /// @brief @p roots without those whose scope ends at or above the element, at @p scopeEnd.
    KRYS_NODISCARD ScopingRoots
      WithoutLimitedRoots(const ScopingRoots &roots, const SelectorList &scopeEnd,
                          const SelectorChecker::CheckingContext &context) const noexcept;

    void AddMatchedRule(const RuleEntry &entry, uint32 specificity, uint32 scopeProximity,
                        const MatchRequest &request) noexcept;

    KRYS_NODISCARD List<MatchedProperties> &DeclarationsForOrigin(DeclarationOrigin origin) noexcept;

    void SortAndTransferMatchedRules(DeclarationOrigin origin) noexcept;

    /// @brief Adds the matched rules not added yet to the result, up to the first from a context below
    /// @p downTo.
    void TransferMatchedRules(DeclarationOrigin origin, Maybe<TreeContext> downTo = {}) noexcept;

    void AddElementStyleProperties(const StyleProperties *properties, CascadeLayerPriority priority,
                                   IsCacheable isCacheable = IsCacheable::Yes,
                                   FromStyleAttribute fromStyleAttribute = FromStyleAttribute::No) noexcept;

    void AddPresentationalHints() noexcept;

    void AddInlineStyle(bool includeSMILProperties) noexcept;

    void AddMatchedProperties(MatchedProperties &&matchedProperties, DeclarationOrigin origin) noexcept;
  };
}
