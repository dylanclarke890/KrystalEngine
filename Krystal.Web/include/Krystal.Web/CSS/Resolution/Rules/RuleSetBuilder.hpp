#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQuery.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Syntax/ParserEnum.hpp"

namespace krys::web::css
{
  class StyleSheetContents;

  /// @brief Fills a rule set from style sheets: evaluates media queries and `@supports` conditions, follows
  /// imports, resolves nesting and `@scope` selectors, and records the cascade layers, `@container` and
  /// `@scope` rules around each style rule. `Finish()` must be called once the sheets are added.
  ///
  /// A rule set can be built in several goes, each adding later sheets: the layers declared so far keep
  /// their order.
  /// @note Resolved nesting and `@scope` selectors are kept in the rules, as they depend only on the sheet.
  class RuleSetBuilder
  {
    KRYS_NON_COPY_MOVABLE(RuleSetBuilder);

  public:
    enum class ShrinkToFit : bool
    {
      No,
      Yes,
    };

  private:
    Ref<RuleSet> _ruleSet;
    const mq::MediaQueryEvaluator &_evaluator;
    /// @brief The rule set's at-rules from earlier builds.
    size_t _earlierAtRuleCount;

    RuleSet::CascadeLayerId _layer {0};
    RuleSet::ContainerRuleId _containerRule {0};
    RuleSet::ScopeRuleId _scopeRule {0};
    EnumSet<UsedRuleType> _usedRuleTypes;
    /// @brief The resolved selectors of the style and `@scope` rules a nested rule is in, innermost last,
    /// with what each comes from.
    List<const SelectorList *> _parentSelectors;
    List<NestedParserContextType> _parentTypes;
    RuleFeatureSet::CollectionContext _featureCollectionContext;
    bool _isFinished {false};

  public:
    RuleSetBuilder(RuleSet &ruleSet, const mq::MediaQueryEvaluator &evaluator) noexcept;

    ~RuleSetBuilder() noexcept;

    /// @brief Adds @p sheet's rules, if @p sheetQuery (its `media`) matches.
    void AddSheet(const StyleSheetContents &sheet, const mq::MediaQueryList &sheetQuery = {}) noexcept;

    /// @brief Adds @p rule outside any grouping rule.
    void AddStyleRule(const StyleRule &rule) noexcept;

    /// @brief Orders the cascade layers and keeps the last `@position-try` rule of each name.
    /// @return The at-rules that define fonts, keyframes, counter styles and registered properties, in the
    /// order a resolver must register them so that later ones win: by layer, then in order of appearance.
    /// After an earlier build, that's the new ones, plus earlier ones from layers above the lowest new one.
    List<Ref<Rule>> Finish(ShrinkToFit shrinkToFit = ShrinkToFit::Yes) noexcept;

  private:
    void AddSheetContents(const StyleSheetContents &sheet) noexcept;

    void AddRules(const List<Ref<Rule>> &rules) noexcept;

    void AddRule(Rule &rule) noexcept;

    void AddStyleRule(StyleRuleWithNesting &rule) noexcept;

    void AddStyleRule(NestedDeclarationsRule &rule) noexcept;

    void AddScopeRule(ScopeRule &rule) noexcept;

    void AddSelectors(const StyleRule &rule) noexcept;

    /// @brief Evaluates @p queries, recording them if their result can change.
    KRYS_NODISCARD bool Evaluate(const mq::MediaQueryList &queries) noexcept;

    /// @brief Enters the layer named @p name in the current one, creating it if it's new; an empty name is a
    /// new anonymous layer.
    void EnterLayer(const CascadeLayerName &name) noexcept;

    void LeaveLayer(const CascadeLayerName &name) noexcept;

    void DeclareLayers(const List<CascadeLayerName> &names) noexcept;

    void SetLayerPriorities() noexcept;
  };
}
