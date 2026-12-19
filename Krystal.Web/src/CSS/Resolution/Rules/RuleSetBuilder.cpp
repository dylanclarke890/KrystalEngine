#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/Cascade/ImportRule.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Selectors/MutableSelector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorParser.hpp"
#include <algorithm>
#include <utility>

namespace krys::web::css
{
  namespace
  {
    /// @brief `:where(:scope)`: the selector of declarations directly in `@scope`, which apply to the scoping
    /// root with no specificity.
    /// @see https://drafts.csswg.org/css-cascade-6/#scoped-declarations
    KRYS_NODISCARD SelectorList WhereScopeSelectorList() noexcept
    {
      auto scope = CreateUnique<MutableSelector>();
      scope->SetMatch(SelectorMatch::PseudoClass);
      scope->SetPseudoClass(SelectorPseudoClass::Scope);
      MutableSelectorList whereArguments;
      whereArguments.push_back(krys::move(scope));

      auto where = CreateUnique<MutableSelector>();
      where->SetMatch(SelectorMatch::PseudoClass);
      where->SetPseudoClass(SelectorPseudoClass::Where);
      where->SetSubSelectors(CreateUnique<SelectorList>(krys::move(whereArguments)));
      MutableSelectorList list;
      list.push_back(krys::move(where));
      return SelectorList(krys::move(list));
    }
  }

  RuleSetBuilder::RuleSetBuilder(RuleSet &ruleSet, const mq::MediaQueryEvaluator &evaluator) noexcept
      : _ruleSet(ShareRef(ruleSet)), _evaluator(evaluator), _earlierAtRuleCount(ruleSet._layeredAtRules.size())
  {
  }

  RuleSetBuilder::~RuleSetBuilder() noexcept
  {
    krys_debug_assert_msg(_isFinished, "A rule set builder must be finished.");
  }

  void RuleSetBuilder::AddSheet(const StyleSheetContents &sheet,
                                const mq::MediaQueryList &sheetQuery) noexcept
  {
    if (Evaluate(sheetQuery))
    {
      AddSheetContents(sheet);
    }
  }

  void RuleSetBuilder::AddStyleRule(const StyleRule &rule) noexcept
  {
    AddSelectors(rule);
  }

  bool RuleSetBuilder::Evaluate(const mq::MediaQueryList &queries) noexcept
  {
    if (queries.empty())
    {
      return true;
    }
    auto result = _evaluator.Evaluate(queries);
    auto dependencies = _evaluator.CollectDynamicDependencies(queries);
    if (dependencies != EnumSet<mq::MediaQueryDynamicDependency> {})
    {
      _ruleSet->_changeableMediaQueries.push_back({.Queries = queries, .Result = result});
      if (dependencies.contains(mq::MediaQueryDynamicDependency::Viewport))
      {
        _ruleSet->_hasViewportDependentMediaQueries = true;
      }
    }
    return result;
  }

  void RuleSetBuilder::AddSheetContents(const StyleSheetContents &sheet) noexcept
  {
    for (auto &layerRule : sheet.LayerRulesBeforeImportRules())
    {
      DeclareLayers(layerRule->NameList());
    }

    for (auto &importRule : sheet.ImportRules())
    {
      if (!importRule->SupportsMatches() || !Evaluate(importRule->MediaQueries()))
      {
        continue;
      }
      // "The layer is added to the layer order even if the import fails to load the stylesheet, but is
      // subject to any import conditions"
      // @see https://drafts.csswg.org/css-cascade-5/#at-import
      const auto &layerName = importRule->GetCascadeLayerName();
      if (layerName)
      {
        EnterLayer(*layerName);
      }
      if (auto *importedSheet = importRule->StyleSheet())
      {
        AddSheetContents(*importedSheet);
      }
      if (layerName)
      {
        LeaveLayer(*layerName);
      }
    }

    AddRules(sheet.ChildRules());
  }

  void RuleSetBuilder::AddRules(const List<Ref<Rule>> &rules) noexcept
  {
    for (auto &rule : rules)
    {
      AddRule(*rule);
    }
  }

  void RuleSetBuilder::AddRule(Rule &rule) noexcept
  {
    switch (rule.Type())
    {
      case RuleType::Style:              AddStyleRule(static_cast<const StyleRule &>(rule)); return;
      case RuleType::StyleWithNesting:   AddStyleRule(static_cast<StyleRuleWithNesting &>(rule)); return;
      case RuleType::NestedDeclarations: AddStyleRule(static_cast<NestedDeclarationsRule &>(rule)); return;
      case RuleType::Scope:              AddScopeRule(static_cast<ScopeRule &>(rule)); return;

      case RuleType::Media:
      {
        auto &mediaRule = static_cast<MediaRule &>(rule);
        if (Evaluate(mediaRule.MediaQueries()))
        {
          AddRules(mediaRule.ChildRules());
        }
        return;
      }

      case RuleType::Supports:
      {
        auto &supportsRule = static_cast<SupportsRule &>(rule);
        if (supportsRule.ConditionIsSupported())
        {
          AddRules(supportsRule.ChildRules());
        }
        return;
      }

      case RuleType::Container:
      {
        auto &containerRule = static_cast<ContainerRule &>(rule);
        _ruleSet->_containerRules.push_back(
          {.Rule = ShareRef<const ContainerRule>(containerRule), .Parent = _containerRule});
        auto outer = std::exchange(_containerRule,
                                   static_cast<RuleSet::ContainerRuleId>(_ruleSet->_containerRules.size()));
        AddRules(containerRule.ChildRules());
        _containerRule = outer;
        return;
      }

      case RuleType::LayerStatement: DeclareLayers(static_cast<LayerRule &>(rule).NameList()); return;
      case RuleType::LayerBlock:
      {
        auto &layerRule = static_cast<LayerRule &>(rule);
        EnterLayer(layerRule.Name());
        AddRules(layerRule.ChildRules());
        LeaveLayer(layerRule.Name());
        return;
      }

      case RuleType::StartingStyle:
      {
        auto outer = std::exchange(_usedRuleTypes, _usedRuleTypes | UsedRuleType::StartingStyle);
        AddRules(static_cast<StartingStyleRule &>(rule).ChildRules());
        _usedRuleTypes = outer;
        return;
      }

      case RuleType::CounterStyle:
      case RuleType::FontFace:
      case RuleType::FontPaletteValues:
      case RuleType::FontFeatureValues:
      case RuleType::Keyframes:
      case RuleType::Property:
      case RuleType::PositionTry:
        _ruleSet->_layeredAtRules.push_back({.Rule = ShareRef(rule), .Layer = _layer});
        return;

      case RuleType::Import:
      case RuleType::Margin:
      case RuleType::Namespace:
      case RuleType::FontFeatureValuesBlock:
      case RuleType::Function:
      case RuleType::FunctionDeclarations:   return;

      case RuleType::Charset:
      case RuleType::Keyframe:               krys_debug_assert(false); return;
    }
  }

  void RuleSetBuilder::AddStyleRule(StyleRuleWithNesting &rule) noexcept
  {
    krys_debug_assert(!rule.OriginalSelectorList().IsEmpty());
    if (rule.GetSelectorList().IsEmpty())
    {
      const SelectorList *parent = _parentSelectors.empty() ? nullptr : _parentSelectors.back();
      bool parentIsScope = !_parentTypes.empty() && _parentTypes.back() == NestedParserContextType::Scope;
      rule.WrapperAdoptSelectorList(
        SelectorParser::ResolveNestingParent(rule.OriginalSelectorList(), parent, parentIsScope));
    }
    AddSelectors(rule);

    _parentSelectors.push_back(&rule.GetSelectorList());
    _parentTypes.push_back(NestedParserContextType::Style);
    AddRules(rule.NestedRules());
    _parentTypes.pop_back();
    _parentSelectors.pop_back();
  }

  void RuleSetBuilder::AddStyleRule(NestedDeclarationsRule &rule) noexcept
  {
    // Nested declarations take their parent style rule's selectors, or apply to the scoping root directly in
    // `@scope`.
    // @see https://drafts.csswg.org/css-nesting/#nested-declarations-rule
    if (rule.GetSelectorList().IsEmpty())
    {
      krys_debug_assert(!_parentTypes.empty());
      if (_parentTypes.back() == NestedParserContextType::Scope)
      {
        rule.WrapperAdoptSelectorList(WhereScopeSelectorList());
      }
      else
      {
        rule.WrapperAdoptSelectorList(SelectorList(*_parentSelectors.back()));
      }
    }
    AddSelectors(rule);
  }

  void RuleSetBuilder::AddScopeRule(ScopeRule &rule) noexcept
  {
    _ruleSet->_scopeRules.push_back({.Rule = ShareRef<const ScopeRule>(rule), .Parent = _scopeRule});
    auto outer = std::exchange(_scopeRule, static_cast<RuleSet::ScopeRuleId>(_ruleSet->_scopeRules.size()));

    // "For the purposes of the style rules in its body and its own <scope-end> selector, the @scope rule is
    // treated as an ancestor style rule, matching the elements matched by its <scope-start> selector."
    // @see https://drafts.csswg.org/css-nesting/#nesting-at-scope
    if (!rule.OriginalScopeStart().IsEmpty() && rule.ScopeStart().IsEmpty())
    {
      const SelectorList *parent = _parentSelectors.empty() ? nullptr : _parentSelectors.back();
      rule.SetScopeStart(SelectorParser::ResolveNestingParent(rule.OriginalScopeStart(), parent));
    }
    if (!rule.OriginalScopeEnd().IsEmpty() && rule.ScopeEnd().IsEmpty())
    {
      rule.SetScopeEnd(SelectorParser::ResolveNestingParent(rule.OriginalScopeEnd(), &rule.ScopeStart()));
    }

    // Without <scope-start>, `&` in the body stays the outer parent's selectors.
    bool startsNestingContext = !rule.ScopeStart().IsEmpty();
    if (startsNestingContext)
    {
      _parentSelectors.push_back(&rule.ScopeStart());
    }
    _parentTypes.push_back(NestedParserContextType::Scope);
    AddRules(rule.ChildRules());
    _parentTypes.pop_back();
    if (startsNestingContext)
    {
      _parentSelectors.pop_back();
    }

    _scopeRule = outer;
  }

  void RuleSetBuilder::AddSelectors(const StyleRule &rule) noexcept
  {
    const auto &selectors = rule.GetSelectorList();
    krys_debug_assert(!selectors.IsEmpty());

    uint32 selectorListIndex = 0;
    for (Maybe<size_t> selectorIndex = 0; selectorIndex;
         selectorIndex = selectors.IndexOfNextSelectorAfter(*selectorIndex), ++selectorListIndex)
    {
      _ruleSet->AddRule(rule, static_cast<uint32>(*selectorIndex), selectorListIndex, _usedRuleTypes,
                        {.Layer = _layer, .ContainerRule = _containerRule, .ScopeRule = _scopeRule},
                        &_featureCollectionContext);
    }
  }

  void RuleSetBuilder::DeclareLayers(const List<CascadeLayerName> &names) noexcept
  {
    for (auto &name : names)
    {
      EnterLayer(name);
      LeaveLayer(name);
    }
  }

  void RuleSetBuilder::EnterLayer(const CascadeLayerName &name) noexcept
  {
    auto &layers = _ruleSet->_cascadeLayers;
    auto createLayer = [&]
    {
      layers.push_back({.Parent = _layer});
      return static_cast<RuleSet::CascadeLayerId>(layers.size());
    };

    // Each anonymous layer is a new one, which no name can refer to.
    if (name.empty())
    {
      _layer = createLayer();
      return;
    }
    // `a.b` is layer `b` in layer `a`.
    for (auto &segment : name)
    {
      auto [it, isNew] = _ruleSet->_cascadeLayerIds.try_emplace({.Parent = _layer, .Name = segment}, 0);
      if (isNew)
      {
        it->second = createLayer();
      }
      _layer = it->second;
    }
  }

  void RuleSetBuilder::LeaveLayer(const CascadeLayerName &name) noexcept
  {
    for (auto depth = std::max<size_t>(name.size(), 1); depth--;)
    {
      _layer = _ruleSet->_cascadeLayers[_layer - 1].Parent;
    }
  }

  void RuleSetBuilder::SetLayerPriorities() noexcept
  {
    // Sibling layers are in the order they're first declared, and a layer's own rules beat those of the
    // layers in it, so the order is the layer tree's post-order.
    // @see https://drafts.csswg.org/css-cascade-5/#layer-ordering
    auto &layers = _ruleSet->_cascadeLayers;
    List<List<RuleSet::CascadeLayerId>> children(layers.size() + 1);
    for (size_t i = 0; i < layers.size(); ++i)
    {
      children[layers[i].Parent].push_back(static_cast<RuleSet::CascadeLayerId>(i + 1));
    }

    // Past the highest priority below unlayered rules, later layers share it.
    uint32 next = RuleSet::CascadeLayerPriorityForPresentationalHints + 1;
    auto order = [&](auto &self, RuleSet::CascadeLayerId parent) -> void
    {
      for (auto child : children[parent])
      {
        self(self, child);
        layers[child - 1].Priority = static_cast<CascadeLayerPriority>(
          std::min<uint32>(next++, RuleSet::CascadeLayerPriorityForUnlayered - 1));
      }
    };
    order(order, 0);
  }

  List<Ref<Rule>> RuleSetBuilder::Finish(ShrinkToFit shrinkToFit) noexcept
  {
    krys_debug_assert(!_isFinished);
    _isFinished = true;
    SetLayerPriorities();

    auto &atRules = _ruleSet->_layeredAtRules;
    auto priority = [&](const RuleSet::LayeredAtRule &atRule)
    {
      return _ruleSet->CascadeLayerPriorityFor(atRule.Layer);
    };

    // "If multiple @position-try rules are declared with the same name, the last one in document order
    // wins", taking layers into account.
    // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-rule
    List<const RuleSet::LayeredAtRule *> inLayerOrder;
    for (auto &atRule : atRules)
    {
      inLayerOrder.push_back(&atRule);
    }
    std::ranges::stable_sort(inLayerOrder, {}, [&](auto *atRule) { return priority(*atRule); });
    _ruleSet->_positionTryRules.clear();
    for (auto *atRule : inLayerOrder)
    {
      if (auto *positionTryRule = DynamicDowncast<PositionTryRule>(*atRule->Rule))
      {
        _ruleSet->_positionTryRules.insert_or_assign(positionTryRule->Name(),
                                                     ShareRefPtr<const PositionTryRule>(positionTryRule));
      }
    }

    // A resolver lets later registrations win. New at-rules come after the earlier ones, so earlier ones in
    // layers above the lowest new one are registered again after it.
    auto lowestNewPriority = RuleSet::CascadeLayerPriorityForUnlayered;
    for (size_t i = _earlierAtRuleCount; i < atRules.size(); ++i)
    {
      lowestNewPriority = std::min(lowestNewPriority, priority(atRules[i]));
    }
    List<Ref<Rule>> toRegister;
    if (_earlierAtRuleCount < atRules.size())
    {
      for (auto *atRule : inLayerOrder)
      {
        auto index = static_cast<size_t>(atRule - atRules.data());
        if ((index >= _earlierAtRuleCount || priority(*atRule) > lowestNewPriority)
            && !Is<PositionTryRule>(*atRule->Rule))
        {
          toRegister.push_back(atRule->Rule);
        }
      }
    }

    if (shrinkToFit == ShrinkToFit::Yes)
    {
      _ruleSet->ShrinkToFit();
    }
    return toRegister;
  }
}
