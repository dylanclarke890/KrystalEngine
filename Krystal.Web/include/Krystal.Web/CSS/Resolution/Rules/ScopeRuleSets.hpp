#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/RuleFeature.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"

namespace krys::web
{
  class CSSStyleSheet;
}

namespace krys::web::css::mq
{
  class MediaQueryEvaluator;
}

namespace krys::web::css
{
  enum class DeclarationOrigin : uint8;
  class StyleResolver;

  /// @brief The rules with one feature that share where a change to it can affect elements, for
  /// invalidation to match the elements there against.
  struct InvalidationRuleSet
  {
    RefPtr<css::RuleSet> RuleSet;
    /// @brief For attributes, the attribute selectors, to test whether a change to the attribute can matter;
    /// for `:has()`, its arguments, to test whether an inserted or removed element can. Otherwise empty.
    SelectorList InvalidationSelectors;
    css::MatchElement MatchElement;
    css::IsNegation IsNegation;
  };

  /// @brief Where selectors on the `style` attribute are.
  enum class SelectorsForStyleAttribute : uint8
  {
    None,
    SubjectPositionOnly,
    NonSubjectPosition,
  };

  /// @brief The rules of a document or shadow tree, for its resolver: the author rules of its style sheets,
  /// the user agent rules whose media queries depend on the document, and the features invalidation looks
  /// up in them and in the shared user agent rules.
  /// @note There are no user style sheets, so no user origin.
  class ScopeRuleSets
  {
    KRYS_NON_COPY_MOVABLE(ScopeRuleSets);

    template <typename T>
    using AtomMap = HashMap<CSSOMStringAtom, UniquePtr<T>>;
    template <typename T>
    using PseudoClassMap = HashMap<PseudoClassInvalidationKey, UniquePtr<T>, PseudoClassInvalidationKeyHash>;

    /// @brief What's worked out from the features when first asked for, until they're collected again.
    struct FeatureCaches
    {
      RefPtr<RuleSet> ScopeBreakingHasRules;
      AtomMap<List<InvalidationRuleSet>> IdRules;
      AtomMap<List<InvalidationRuleSet>> ClassRules;
      AtomMap<List<InvalidationRuleSet>> AttributeRules;
      PseudoClassMap<List<InvalidationRuleSet>> PseudoClassRules;
      PseudoClassMap<List<InvalidationRuleSet>> HasPseudoClassRules;
      Maybe<HashSet<CSSOMStringAtom>> CustomPropertyNamesInStyleContainerQueries;
      Maybe<SelectorsForStyleAttribute> SelectorsForStyleAttribute;
    };

  private:
    StyleResolver &_resolver;
    Ref<RuleSet> _authorRules;
    bool _isAuthorStyleDefined {false};
    /// @brief The counter styles of a shadow tree's `@counter-style` rules; a document's are its scope's.
    CounterStyleRegistry _shadowTreeCounterStyles;
    /// @brief Attributes `attr()` reads in `content`, kept over collecting the features again.
    HashSet<CSSOMStringAtom> _contentAttributeNames;
    bool _isInvalidatingStyleWithRuleSets {false};

    // Built when first needed, and again once the shared user agent rules change.
    mutable RefPtr<RuleSet> _userAgentMediaRules;
    mutable uint32 _userAgentMediaRulesVersion {0};
    mutable RuleFeatureSet _features;
    mutable uint32 _featuresUserAgentVersion {0};
    mutable FeatureCaches _caches;

  public:
    explicit ScopeRuleSets(StyleResolver &resolver) noexcept;

    ~ScopeRuleSets() noexcept;

    KRYS_NODISCARD bool IsAuthorStyleDefined() const noexcept
    {
      return _isAuthorStyleDefined;
    }

    KRYS_NODISCARD RuleSet &AuthorStyle() const noexcept
    {
      return *_authorRules;
    }

    /// @brief The user agent rules under `@media` rules that depend on the document.
    KRYS_NODISCARD RuleSet *UserAgentMediaQueryStyle() const noexcept;

    /// @brief The rules of @p origin this tree has: none for the user origin.
    KRYS_NODISCARD RuleSet *StyleForDeclarationOrigin(DeclarationOrigin origin) noexcept;

    KRYS_NODISCARD const RuleFeatureSet &Features() const noexcept;

    /// @brief The counter styles of this shadow tree's `@counter-style` rules.
    KRYS_NODISCARD CounterStyleRegistry &ShadowTreeCounterStyles() noexcept
    {
      return _shadowTreeCounterStyles;
    }

    KRYS_NODISCARD RuleSet *ScopeBreakingHasPseudoClassInvalidationRuleSet() const noexcept
    {
      return _caches.ScopeBreakingHasRules.get();
    }

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      IdInvalidationRuleSets(const CSSOMStringAtom &id) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      ClassInvalidationRuleSets(const CSSOMStringAtom &className) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      AttributeInvalidationRuleSets(const CSSOMStringAtom &attributeName) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      PseudoClassInvalidationRuleSets(const PseudoClassInvalidationKey &pseudoClassKey) const noexcept;

    KRYS_NODISCARD const List<InvalidationRuleSet> *
      HasPseudoClassInvalidationRuleSets(const PseudoClassInvalidationKey &key) const noexcept;

    /// @brief The custom properties `style()` container queries test.
    KRYS_NODISCARD const HashSet<CSSOMStringAtom> &
      CustomPropertyNamesInStyleContainerQueries() const noexcept;

    KRYS_NODISCARD SelectorsForStyleAttribute GetSelectorsForStyleAttribute() const noexcept;

    /// @brief Drops the author rules, before the style sheets are added again.
    void ResetAuthorStyle() noexcept;

    void AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets,
                                 const mq::MediaQueryEvaluator &mediaQueryEvaluator) noexcept;

    void ResetUserAgentMediaQueryStyle() noexcept;

    KRYS_NODISCARD bool HasViewportDependentMediaQueries() const noexcept;

    KRYS_NODISCARD bool HasContainerQueries() const noexcept;

    KRYS_NODISCARD bool HasScopeRules() const noexcept;

    /// @brief Whether a media query that decided which rules a rule set holds gives another result now, so
    /// the rule sets must be built again.
    KRYS_NODISCARD bool MediaQueryResultsChanged(const mq::MediaQueryEvaluator &evaluator) noexcept;

    /// @brief Registers an attribute that generated content reads with `attr()`, so changing it restyles the
    /// element. Registrations outlast collecting the features again.
    void RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept;

    /// @brief Marks the rule sets as used by invalidation until the returned guard goes; the features mustn't
    /// be collected again meanwhile.
    KRYS_NODISCARD SetForScope<bool> InvalidatingStyleScope() noexcept
    {
      return {_isInvalidatingStyleWithRuleSets, true};
    }

    /// @brief Whether @p predicate is true of the author rules.
    KRYS_NODISCARD bool HasMatchingAuthorStyle(const Func<bool(RuleSet &)> &predicate) noexcept
    {
      return predicate(*_authorRules);
    }

  private:
    /// @brief The rule sets of this tree.
    KRYS_NODISCARD SmallList<RuleSet *, 2> RuleSets() const noexcept;

    void CollectFeatures() const noexcept;

    /// @brief Registers @p atRules, from `RuleSetBuilder::Finish()`, with the resolver.
    void RegisterAtRules(const List<Ref<Rule>> &atRules) noexcept;
  };

  inline const RuleFeatureSet &ScopeRuleSets::Features() const noexcept
  {
    if (_featuresUserAgentVersion != UserAgentRules::Singleton().Version())
    {
      CollectFeatures();
    }
    return _features;
  }
}
