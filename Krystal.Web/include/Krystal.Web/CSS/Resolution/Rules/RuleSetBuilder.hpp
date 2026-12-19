/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2003-2021 Apple Inc. All rights reserved.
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
 *
 */

#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Web/CSS/MediaQueries/GenericMediaQueryTypes.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQuery.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Syntax/ParserEnum.hpp"

namespace krys::web::css
{
  class StyleSheetContents;
}

namespace krys::web::css
{
  class StyleResolver;

  /// @brief Adds the style rules of style sheets to a rule set, evaluating media queries, resolving nesting
  /// and assigning cascade layers, container queries and scopes. Finishes the rule set when destroyed.
  class RuleSetBuilder
  {
    KRYS_NON_COPY_MOVABLE(RuleSetBuilder);

  public:
    enum class ShrinkToFit : bool
    {
      Enable,
      Disable,
    };

  private:
    struct CascadeLayerNameHash
    {
      KRYS_NODISCARD size_t operator()(const CascadeLayerName &name) const noexcept
      {
        size_t hash = FastHash<size_t> {}(name.size());
        for (const auto &segment : name)
        {
          hash = CombineFastHashes(hash, segment);
        }
        return hash;
      }
    };

    struct MediaQueryCollector
    {
      struct DynamicContext
      {
        const mq::MediaQueryList &Queries;
        List<size_t> AffectedRulePositions;
        HashSet<const StyleRule *> AffectedRules;
        List<Ref<const StyleRule>> AffectedRulesInOrder;
      };

      const mq::MediaQueryEvaluator &Evaluator;
      bool CollectDynamic {false};
      List<DynamicContext> DynamicContextStack;
      List<RuleSet::DynamicMediaQueryRules> DynamicMediaQueryRules;
      EnumSet<mq::MediaQueryDynamicDependency> AllDynamicDependencies {};

      KRYS_NODISCARD bool PushAndEvaluate(const mq::MediaQueryList &mediaQueries) noexcept;

      void Pop(const mq::MediaQueryList &mediaQueries) noexcept;

      void AddRuleIfNeeded(uint32 position, const StyleRule &rule) noexcept;
    };

    RefPtr<RuleSet> _ruleSet;
    MediaQueryCollector _mediaQueryCollector;
    StyleResolver *_resolver {nullptr};
    const ShrinkToFit _shrinkToFit {ShrinkToFit::Enable};

    CascadeLayerName _resolvedCascadeLayerName;
    HashMap<CascadeLayerName, RuleSet::CascadeLayerIdentifier, CascadeLayerNameHash>
      _cascadeLayerIdentifierMap;
    RuleSet::CascadeLayerIdentifier _currentCascadeLayerIdentifier {0};
    List<const SelectorList *> _selectorListStack;
    List<NestedParserContextType> _ancestorStack;

    RuleSet::ContainerQueryIdentifier _currentContainerQueryIdentifier {0};
    RuleSet::ScopeRuleIdentifier _currentScopeIdentifier {0};

    EnumSet<UsedRuleType> _usedRuleTypes;

    List<RuleSet::ResolverMutatingRule> _collectedResolverMutatingRules;
    bool _requiresStaticMediaQueryEvaluation {false};

    RuleFeatureSet::CollectionContext _featureCollectionContext;

    explicit RuleSetBuilder(const mq::MediaQueryEvaluator &evaluator) noexcept;

  public:
    RuleSetBuilder(RuleSet &ruleSet, const mq::MediaQueryEvaluator &evaluator,
                   StyleResolver *resolver = nullptr, ShrinkToFit shrinkToFit = ShrinkToFit::Enable) noexcept;

    ~RuleSetBuilder() noexcept;

    void AddRulesFromSheet(const StyleSheetContents &sheet,
                           const mq::MediaQueryList &sheetQuery = {}) noexcept;

    void AddStyleRule(const StyleRule &rule) noexcept;

  private:
    void AddStyleRule(StyleRuleWithNesting &rule) noexcept;

    void AddStyleRule(NestedDeclarationsRule &rule) noexcept;

    void AddRulesFromSheetContents(const StyleSheetContents &sheet) noexcept;

    void AddChildRules(const List<Ref<Rule>> &rules) noexcept;

    void AddChildRule(Ref<Rule> rule) noexcept;

    void DisallowDynamicMediaQueryEvaluationIfNeeded() noexcept;

    void AddStyleRuleWithSelectorList(const SelectorList &selectorList, const StyleRule &rule) noexcept;

    void RegisterLayers(const List<CascadeLayerName> &names) noexcept;

    void PushCascadeLayer(const CascadeLayerName &name) noexcept;

    void PopCascadeLayer(const CascadeLayerName &name) noexcept;

    void UpdateCascadeLayerPriorities() noexcept;

    void AddMutatingRulesToResolver() noexcept;

    void UpdateDynamicMediaQueries() noexcept;

    void ResolveSelectorListWithNesting(StyleRuleWithNesting &rule) noexcept;
  };
}
