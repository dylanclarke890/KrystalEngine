/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2012 Google Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/Animations/KeyframesRule.hpp"
#include "Krystal.Web/CSS/Cascade/ImportRule.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Web/CSS/Selectors/MutableSelector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorParser.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include <algorithm>
#include <random>
#include <utility>

namespace krys::web::css
{
  namespace
  {
    /// @brief A random number, to give anonymous cascade layers names no author layer can have.
    KRYS_NODISCARD uint64 RandomNumber() noexcept
    {
      static std::mt19937_64 engine {std::random_device {}()};
      return engine();
    }
  }

  RuleSetBuilder::RuleSetBuilder(RuleSet &ruleSet, const mq::MediaQueryEvaluator &evaluator,
                                 StyleResolver *resolver, ShrinkToFit shrinkToFit) noexcept
      : _ruleSet(ShareRefPtr(&ruleSet)), _mediaQueryCollector({.Evaluator = evaluator}), _resolver(resolver),
        _shrinkToFit(shrinkToFit)
  {
  }

  RuleSetBuilder::RuleSetBuilder(const mq::MediaQueryEvaluator &evaluator) noexcept
      : _mediaQueryCollector({.Evaluator = evaluator, .CollectDynamic = true})
  {
  }

  RuleSetBuilder::~RuleSetBuilder() noexcept
  {
    if (!_ruleSet)
    {
      return;
    }

    UpdateCascadeLayerPriorities();
    UpdateDynamicMediaQueries();
    AddMutatingRulesToResolver();

    if (_shrinkToFit == ShrinkToFit::Enable)
    {
      _ruleSet->ShrinkToFit();
    }
  }

  void RuleSetBuilder::AddRulesFromSheet(const StyleSheetContents &sheet,
                                         const mq::MediaQueryList &sheetQuery) noexcept
  {
    auto canUseDynamicMediaQueryEvaluation = [&]
    {
      if (!_resolver)
      {
        return false;
      }

      RuleSetBuilder dynamicEvaluationScanner(_mediaQueryCollector.Evaluator);
      if (dynamicEvaluationScanner._mediaQueryCollector.PushAndEvaluate(sheetQuery))
      {
        dynamicEvaluationScanner.AddRulesFromSheetContents(sheet);
      }
      dynamicEvaluationScanner._mediaQueryCollector.Pop(sheetQuery);

      return !dynamicEvaluationScanner._requiresStaticMediaQueryEvaluation;
    };

    _mediaQueryCollector.CollectDynamic = canUseDynamicMediaQueryEvaluation();

    if (_mediaQueryCollector.PushAndEvaluate(sheetQuery))
    {
      AddRulesFromSheetContents(sheet);
    }
    _mediaQueryCollector.Pop(sheetQuery);
  }

  void RuleSetBuilder::AddChildRules(const List<Ref<Rule>> &rules) noexcept
  {
    for (auto &rule : rules)
    {
      if (_requiresStaticMediaQueryEvaluation)
      {
        return;
      }
      AddChildRule(rule);
    }
  }

  void RuleSetBuilder::AddChildRule(Ref<Rule> rule) noexcept
  {
    switch (rule->Type())
    {
      case RuleType::StyleWithNesting:
        if (_ruleSet)
        {
          AddStyleRule(static_cast<StyleRuleWithNesting &>(*rule));
          return;
        }
        // The dynamic media query scan still looks for layers and at-rules in the nested rules.
        AddChildRules(static_cast<StyleRuleWithNesting &>(*rule).NestedRules());
        return;

      case RuleType::Style:
        if (_ruleSet)
        {
          AddStyleRule(static_cast<const StyleRule &>(*rule));
        }
        return;

      case RuleType::NestedDeclarations:
        if (_ruleSet)
        {
          AddStyleRule(static_cast<NestedDeclarationsRule &>(*rule));
        }
        return;

      case RuleType::Scope:
      {
        auto &scopeRule = static_cast<ScopeRule &>(*rule);
        auto previousScopeIdentifier = _currentScopeIdentifier;
        if (_ruleSet)
        {
          _ruleSet->_scopeRules.push_back(
            {.ScopeRule = ShareRef<const ScopeRule>(scopeRule), .Parent = previousScopeIdentifier});
          _currentScopeIdentifier = static_cast<RuleSet::ScopeRuleIdentifier>(_ruleSet->_scopeRules.size());
        }

        // @see https://drafts.csswg.org/css-nesting/#nesting-at-scope
        // For the purposes of the style rules in its body and its own <scope-end> selector,
        // the @scope rule is treated as an ancestor style rule, matching the elements matched by its
        // <scope-start> selector. The dynamic media query scan doesn't track the parent style rules, so it
        // leaves the selectors unresolved.
        if (_ruleSet && !scopeRule.OriginalScopeStart().IsEmpty() && scopeRule.ScopeStart().IsEmpty())
        {
          const SelectorList *parentResolvedSelectorList = nullptr;
          if (!_selectorListStack.empty())
          {
            parentResolvedSelectorList = _selectorListStack.back();
          }
          scopeRule.SetScopeStart(
            SelectorParser::ResolveNestingParent(scopeRule.OriginalScopeStart(), parentResolvedSelectorList));
        }
        if (_ruleSet && !scopeRule.OriginalScopeEnd().IsEmpty() && scopeRule.ScopeEnd().IsEmpty())
        {
          scopeRule.SetScopeEnd(
            SelectorParser::ResolveNestingParent(scopeRule.OriginalScopeEnd(), &scopeRule.ScopeStart()));
        }

        const auto &scopeStart = scopeRule.ScopeStart();
        // If <scope-start> is empty, it doesn't create a nesting context (the nesting selector might
        // eventually be replaced by :scope)
        if (!scopeStart.IsEmpty())
        {
          _selectorListStack.push_back(&scopeStart);
        }
        _ancestorStack.push_back(NestedParserContextType::Scope);
        AddChildRules(scopeRule.ChildRules());
        _ancestorStack.pop_back();
        if (!scopeStart.IsEmpty())
        {
          _selectorListStack.pop_back();
        }

        if (_ruleSet)
        {
          _currentScopeIdentifier = previousScopeIdentifier;
        }
        return;
      }

      case RuleType::Media:
      {
        auto &mediaRule = static_cast<MediaRule &>(*rule);
        if (_mediaQueryCollector.PushAndEvaluate(mediaRule.MediaQueries()))
        {
          AddChildRules(mediaRule.ChildRules());
        }
        _mediaQueryCollector.Pop(mediaRule.MediaQueries());
        return;
      }

      case RuleType::Container:
      {
        auto &containerRule = static_cast<ContainerRule &>(*rule);
        auto previousContainerQueryIdentifier = _currentContainerQueryIdentifier;
        if (_ruleSet)
        {
          _ruleSet->_containerQueries.push_back(
            {.ContainerRule = ShareRef<const ContainerRule>(containerRule),
             .Parent = previousContainerQueryIdentifier});
          _currentContainerQueryIdentifier =
            static_cast<RuleSet::ContainerQueryIdentifier>(_ruleSet->_containerQueries.size());
        }
        AddChildRules(containerRule.ChildRules());
        if (_ruleSet)
        {
          _currentContainerQueryIdentifier = previousContainerQueryIdentifier;
        }
        return;
      }

      case RuleType::LayerBlock:
      case RuleType::LayerStatement:
      {
        DisallowDynamicMediaQueryEvaluationIfNeeded();

        auto &layerRule = static_cast<LayerRule &>(*rule);
        if (layerRule.IsStatement())
        {
          // Statement syntax just registers the layers.
          RegisterLayers(layerRule.NameList());
          return;
        }
        // Block syntax.
        PushCascadeLayer(layerRule.Name());
        AddChildRules(layerRule.ChildRules());
        PopCascadeLayer(layerRule.Name());
        return;
      }

      case RuleType::StartingStyle:
      {
        auto previousUsedRuleTypes =
          std::exchange(_usedRuleTypes, _usedRuleTypes | UsedRuleType::StartingStyle);
        AddChildRules(static_cast<StartingStyleRule &>(*rule).ChildRules());
        _usedRuleTypes = previousUsedRuleTypes;
        return;
      }

      case RuleType::CounterStyle:
      case RuleType::FontFace:
      case RuleType::FontPaletteValues:
      case RuleType::FontFeatureValues:
      case RuleType::Keyframes:
      case RuleType::Property:
      case RuleType::PositionTry:
        DisallowDynamicMediaQueryEvaluationIfNeeded();
        if (_resolver)
        {
          _collectedResolverMutatingRules.push_back(
            {.Rule = krys::move(rule), .LayerIdentifier = _currentCascadeLayerIdentifier});
        }
        return;

      case RuleType::Supports:
      {
        auto &supportsRule = static_cast<SupportsRule &>(*rule);
        if (supportsRule.ConditionIsSupported())
        {
          AddChildRules(supportsRule.ChildRules());
        }
        return;
      }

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

  void RuleSetBuilder::AddRulesFromSheetContents(const StyleSheetContents &sheet) noexcept
  {
    for (auto &rule : sheet.LayerRulesBeforeImportRules())
    {
      RegisterLayers(rule->NameList());
    }

    for (auto &rule : sheet.ImportRules())
    {
      if (!rule->SupportsMatches())
      {
        continue;
      }

      if (_mediaQueryCollector.PushAndEvaluate(rule->MediaQueries()))
      {
        // "The layer is added to the layer order even if the import fails to load the stylesheet, but is
        // subject to any import conditions"
        // @see https://drafts.csswg.org/css-cascade-5/#at-import
        auto &cascadeLayerName = rule->GetCascadeLayerName();
        if (cascadeLayerName)
        {
          DisallowDynamicMediaQueryEvaluationIfNeeded();
          PushCascadeLayer(*cascadeLayerName);
        }

        if (rule->StyleSheet())
        {
          AddRulesFromSheetContents(*rule->StyleSheet());
        }

        if (cascadeLayerName)
        {
          PopCascadeLayer(*cascadeLayerName);
        }
      }
      _mediaQueryCollector.Pop(rule->MediaQueries());
    }

    AddChildRules(sheet.ChildRules());
  }

  void RuleSetBuilder::ResolveSelectorListWithNesting(StyleRuleWithNesting &rule) noexcept
  {
    const SelectorList *parentResolvedSelectorList = nullptr;
    bool parentIsScopeRule = false;
    if (!_selectorListStack.empty())
    {
      parentResolvedSelectorList = _selectorListStack.back();
      parentIsScopeRule = _ancestorStack.back() == NestedParserContextType::Scope;
    }

    auto resolvedSelectorList = SelectorParser::ResolveNestingParent(
      rule.OriginalSelectorList(), parentResolvedSelectorList, parentIsScopeRule);
    rule.WrapperAdoptSelectorList(krys::move(resolvedSelectorList));
  }

  void RuleSetBuilder::AddStyleRuleWithSelectorList(const SelectorList &selectorList,
                                                    const StyleRule &rule) noexcept
  {
    // Empty selector list are only valid in forgiving selector list inside some functional pseudo-class.
    // It should not happen here.
    krys_debug_assert(!selectorList.IsEmpty());

    uint32 selectorListIndex = 0;
    for (Maybe<size_t> selectorIndex = 0; selectorIndex;
         selectorIndex = selectorList.IndexOfNextSelectorAfter(*selectorIndex))
    {
      RuleData ruleData(rule, static_cast<uint32>(*selectorIndex), selectorListIndex, _ruleSet->RuleCount(),
                        _usedRuleTypes);
      _mediaQueryCollector.AddRuleIfNeeded(ruleData);
      _ruleSet->AddRule(krys::move(ruleData), _currentCascadeLayerIdentifier,
                        _currentContainerQueryIdentifier, _currentScopeIdentifier,
                        &_featureCollectionContext);
      ++selectorListIndex;
    }
  }

  void RuleSetBuilder::AddStyleRule(StyleRuleWithNesting &rule) noexcept
  {
    krys_debug_assert(!rule.OriginalSelectorList().IsEmpty());

    if (rule.GetSelectorList().IsEmpty())
    {
      ResolveSelectorListWithNesting(rule);
    }

    const auto &selectorList = rule.GetSelectorList();
    AddStyleRuleWithSelectorList(selectorList, rule);

    // Process nested rules
    _selectorListStack.push_back(&selectorList);
    _ancestorStack.push_back(NestedParserContextType::Style);
    for (auto &nestedRule : rule.NestedRules())
    {
      AddChildRule(nestedRule);
    }
    _ancestorStack.pop_back();
    _selectorListStack.pop_back();
  }

  void RuleSetBuilder::AddStyleRule(const StyleRule &rule) noexcept
  {
    AddStyleRuleWithSelectorList(rule.GetSelectorList(), rule);
  }

  void RuleSetBuilder::AddStyleRule(NestedDeclarationsRule &rule) noexcept
  {
    auto whereScopeSelector = []
    {
      auto scopeSelector = CreateUnique<MutableSelector>();
      scopeSelector->SetMatch(SelectorMatch::PseudoClass);
      scopeSelector->SetPseudoClass(SelectorPseudoClass::Scope);

      MutableSelectorList scopeList;
      scopeList.push_back(krys::move(scopeSelector));

      auto whereSelector = CreateUnique<MutableSelector>();
      whereSelector->SetMatch(SelectorMatch::PseudoClass);
      whereSelector->SetPseudoClass(SelectorPseudoClass::Where);
      whereSelector->SetSubSelectors(CreateUnique<SelectorList>(krys::move(scopeList)));

      MutableSelectorList whereList;
      whereList.push_back(krys::move(whereSelector));
      return whereList;
    };

    auto selectorList = [&]
    {
      krys_debug_assert(!_ancestorStack.empty());

      if (_ancestorStack.back() == NestedParserContextType::Style)
      {
        krys_debug_assert(!_selectorListStack.empty());
        return SelectorList(*_selectorListStack.back());
      }

      if (_ancestorStack.back() == NestedParserContextType::Scope)
      {
        return SelectorList(whereScopeSelector());
      }

      krys_debug_assert(false);
      return SelectorList();
    };

    if (rule.GetSelectorList().IsEmpty())
    {
      rule.WrapperAdoptSelectorList(selectorList());
    }

    AddStyleRuleWithSelectorList(rule.GetSelectorList(), rule);
  }

  void RuleSetBuilder::DisallowDynamicMediaQueryEvaluationIfNeeded() noexcept
  {
    bool isScanningForDynamicEvaluation = !_ruleSet;
    if (isScanningForDynamicEvaluation && !_mediaQueryCollector.DynamicContextStack.empty())
    {
      _requiresStaticMediaQueryEvaluation = true;
    }
  }

  void RuleSetBuilder::RegisterLayers(const List<CascadeLayerName> &names) noexcept
  {
    for (auto &name : names)
    {
      PushCascadeLayer(name);
      PopCascadeLayer(name);
    }
  }

  void RuleSetBuilder::PushCascadeLayer(const CascadeLayerName &name) noexcept
  {
    if (!_ruleSet)
    {
      return;
    }

    if (_cascadeLayerIdentifierMap.empty() && !_ruleSet->_cascadeLayers.empty())
    {
      // For incremental build, reconstruct the name->identifier map.
      RuleSet::CascadeLayerIdentifier identifier = 0;
      for (auto &layer : _ruleSet->_cascadeLayers)
      {
        _cascadeLayerIdentifierMap.try_emplace(layer.ResolvedName, ++identifier);
      }
    }

    auto nameResolvingAnonymous = [&]
    {
      if (name.empty())
      {
        // Make unique name for an anonymous layer.
        StringBuilder anonymousName;
        anonymousName.Append(u8"anon_", RandomNumber());
        return CascadeLayerName {anonymousName.ToAtomString()};
      }
      return name;
    };

    // For hierarchical names we register the containing layers individually first.
    for (auto &nameSegment : nameResolvingAnonymous())
    {
      _resolvedCascadeLayerName.push_back(nameSegment);
      auto it = _cascadeLayerIdentifierMap.find(_resolvedCascadeLayerName);
      if (it == _cascadeLayerIdentifierMap.end())
      {
        // Previously unseen layer.
        _ruleSet->_cascadeLayers.push_back(
          {.ResolvedName = _resolvedCascadeLayerName, .ParentIdentifier = _currentCascadeLayerIdentifier});
        it = _cascadeLayerIdentifierMap
               .emplace(_resolvedCascadeLayerName,
                        static_cast<RuleSet::CascadeLayerIdentifier>(_ruleSet->_cascadeLayers.size()))
               .first;
      }
      _currentCascadeLayerIdentifier = it->second;
    }
  }

  void RuleSetBuilder::PopCascadeLayer(const CascadeLayerName &name) noexcept
  {
    if (!_ruleSet)
    {
      return;
    }

    for (auto size = name.empty() ? 1 : name.size(); size--;)
    {
      _resolvedCascadeLayerName.pop_back();
      _currentCascadeLayerIdentifier =
        _ruleSet->CascadeLayerForIdentifier(_currentCascadeLayerIdentifier).ParentIdentifier;
    }
  }

  void RuleSetBuilder::UpdateCascadeLayerPriorities() noexcept
  {
    if (_cascadeLayerIdentifierMap.empty())
    {
      return;
    }

    auto compare = [&](auto a, auto b)
    {
      while (true)
      {
        // Identifiers are in parse order.
        auto aParent = _ruleSet->CascadeLayerForIdentifier(a).ParentIdentifier;
        auto bParent = _ruleSet->CascadeLayerForIdentifier(b).ParentIdentifier;

        // For sibling layers, the later layer in parse order has a higher priority.
        if (aParent == bParent)
        {
          return a < b;
        }

        // For nested layers, the parent layer has a higher priority.
        if (aParent == b)
        {
          return true;
        }
        if (a == bParent)
        {
          return false;
        }

        // Traverse to parent. Parent layer identifiers are always lower.
        if (aParent > bParent)
        {
          a = aParent;
        }
        else
        {
          b = bParent;
        }
      }
    };

    auto layerCount = _ruleSet->_cascadeLayers.size();

    List<RuleSet::CascadeLayerIdentifier> layersInPriorityOrder(layerCount);
    for (size_t i = 0; i < layerCount; ++i)
    {
      layersInPriorityOrder[i] = static_cast<RuleSet::CascadeLayerIdentifier>(i + 1);
    }

    std::ranges::sort(layersInPriorityOrder, compare);

    // Priorities matter only relative to each other, so assign them enforcing these constraints:
    // - Layers must get a priority greater than RuleSet::CascadeLayerPriorityForPresentationalHints.
    // - Layers must get a priority smaller than RuleSet::CascadeLayerPriorityForUnlayered.
    // - A layer must get at least the same priority as the previous one.
    // - A layer should get more priority than the previous one, but this may be impossible if there are too
    // many
    //   layers. In that case, the last layers will get the maximum priority for layers,
    //   RuleSet::CascadeLayerPriorityForUnlayered - 1.
    for (size_t i = 0; i < layerCount; ++i)
    {
      auto priority = std::min<size_t>(i + RuleSet::CascadeLayerPriorityForPresentationalHints + 1,
                                       RuleSet::CascadeLayerPriorityForUnlayered - 1);
      _ruleSet->CascadeLayerForIdentifier(layersInPriorityOrder[i]).Priority =
        static_cast<CascadeLayerPriority>(priority);
    }
  }

  void RuleSetBuilder::AddMutatingRulesToResolver() noexcept
  {
    if (!_resolver)
    {
      return;
    }

    // Rules registered later win, so at-rules are registered in layer order (then in order of appearance).
    // @see https://drafts.csswg.org/css-cascade-5/#layering
    if (_collectedResolverMutatingRules.empty())
    {
      return;
    }

    auto priority = [&](const RuleSet::ResolverMutatingRule &rule)
    {
      return _ruleSet->CascadeLayerPriorityForIdentifier(rule.LayerIdentifier);
    };

    auto &storedRules = _ruleSet->_resolverMutatingRules;
    auto firstNewIndex = storedRules.size();
    for (auto &rule : _collectedResolverMutatingRules)
    {
      storedRules.push_back(krys::move(rule));
    }
    _collectedResolverMutatingRules.clear();

    // The new rules beat the earlier ones of their layer or a lower one by coming later. Earlier rules in a
    // higher layer than some new rule are registered again after it, to keep winning.
    auto lowestNewPriority = RuleSet::CascadeLayerPriorityForUnlayered;
    for (size_t i = firstNewIndex; i < storedRules.size(); ++i)
    {
      lowestNewPriority = std::min(lowestNewPriority, priority(storedRules[i]));
    }
    List<RuleSet::ResolverMutatingRule> rulesToAdd;
    for (size_t i = 0; i < storedRules.size(); ++i)
    {
      if (i >= firstNewIndex || priority(storedRules[i]) > lowestNewPriority)
      {
        rulesToAdd.push_back(storedRules[i]);
      }
    }
    std::ranges::stable_sort(rulesToAdd, {}, priority);

    for (auto &collectedRule : rulesToAdd)
    {
      auto &rule = *collectedRule.Rule;
      if (auto *styleRuleFontFace = DynamicDowncast<FontFaceRule>(rule))
      {
        _resolver->Document().GetFontSelector().AddFontFaceRule(*styleRuleFontFace, false);
        _resolver->InvalidateMatchedDeclarationsCache();
        continue;
      }
      if (auto *styleRuleFontPaletteValues = DynamicDowncast<FontPaletteValuesRule>(rule))
      {
        _resolver->Document().GetFontSelector().AddFontPaletteValuesRule(*styleRuleFontPaletteValues);
        _resolver->InvalidateMatchedDeclarationsCache();
        continue;
      }
      if (auto *styleRuleFontFeatureValues = DynamicDowncast<FontFeatureValuesRule>(rule))
      {
        _resolver->Document().GetFontSelector().AddFontFeatureValuesRule(*styleRuleFontFeatureValues);
        _resolver->InvalidateMatchedDeclarationsCache();
        continue;
      }

      if (auto *styleRuleKeyframes = DynamicDowncast<KeyframesRule>(rule))
      {
        _resolver->AddKeyframeStyle(ShareRef(*styleRuleKeyframes));
        continue;
      }

      if (auto *styleRuleCounterStyle = DynamicDowncast<CounterStyleRule>(rule))
      {
        // FIXME: A shadow tree's counter styles should be registered for that tree, not dropped.
        if (_resolver->GetScopeType() == StyleResolver::ScopeType::ShadowTree)
        {
          continue;
        }
        auto &registry = _resolver->Document().StyleScope().GetCounterStyleRegistry();
        registry.AddCounterStyle(styleRuleCounterStyle->Descriptors());
        continue;
      }

      if (auto *styleRuleProperty = DynamicDowncast<PropertyRule>(rule))
      {
        // "A @property is invalid if it occurs in a stylesheet inside of a shadow tree, and must be ignored."
        // @see https://drafts.css-houdini.org/css-properties-values-api/#at-property-rule
        if (_resolver->GetScopeType() == StyleResolver::ScopeType::ShadowTree)
        {
          continue;
        }
        auto &registry = _resolver->Document().StyleScope().GetCustomPropertyRegistry();
        registry.RegisterFromStylesheet(styleRuleProperty->GetDescriptor());
        continue;
      }

      if (auto *positionTryRule = DynamicDowncast<PositionTryRule>(rule))
      {
        // "If multiple @position-try rules are declared with the same name, the last one in document order
        // wins."
        // @see https://drafts.csswg.org/css-anchor-position-1/#fallback-rule
        _ruleSet->_positionTryRules.insert_or_assign(positionTryRule->Name(),
                                                     ShareRefPtr<const PositionTryRule>(positionTryRule));
      }
    }
  }

  void RuleSetBuilder::UpdateDynamicMediaQueries() noexcept
  {
    if (_mediaQueryCollector.AllDynamicDependencies.contains(mq::MediaQueryDynamicDependency::Viewport))
    {
      _ruleSet->_hasViewportDependentMediaQueries = true;
    }

    if (!_mediaQueryCollector.DynamicMediaQueryRules.empty())
    {
      auto firstNewIndex = _ruleSet->_dynamicMediaQueryRules.size();
      for (auto &rules : _mediaQueryCollector.DynamicMediaQueryRules)
      {
        _ruleSet->_dynamicMediaQueryRules.push_back(krys::move(rules));
      }
      _mediaQueryCollector.DynamicMediaQueryRules.clear();

      // Set the initial values.
      (void)_ruleSet->EvaluateDynamicMediaQueryRules(_mediaQueryCollector.Evaluator, firstNewIndex);
    }
  }

  bool RuleSetBuilder::MediaQueryCollector::PushAndEvaluate(const mq::MediaQueryList &mediaQueries) noexcept
  {
    if (mediaQueries.empty())
    {
      return true;
    }

    auto dynamicDependencies = Evaluator.CollectDynamicDependencies(mediaQueries);
    AllDynamicDependencies |= dynamicDependencies;

    if (dynamicDependencies != EnumSet<mq::MediaQueryDynamicDependency> {})
    {
      DynamicContextStack.push_back({.Queries = mediaQueries});
      if (CollectDynamic)
      {
        return true;
      }
    }
    return Evaluator.Evaluate(mediaQueries);
  }

  void RuleSetBuilder::MediaQueryCollector::Pop(const mq::MediaQueryList &mediaQueries) noexcept
  {
    if (DynamicContextStack.empty() || &DynamicContextStack.back().Queries != &mediaQueries)
    {
      return;
    }

    if (!DynamicContextStack.back().AffectedRulePositions.empty() || !CollectDynamic)
    {
      RuleSet::DynamicMediaQueryRules rules;
      for (auto &context : DynamicContextStack)
      {
        rules.MediaQueries.push_back(context.Queries);
      }

      if (CollectDynamic)
      {
        rules.AffectedRulePositions = DynamicContextStack.back().AffectedRulePositions;
        rules.AffectedRules = DynamicContextStack.back().AffectedRulesInOrder;
      }
      else
      {
        rules.RequiresFullReset = true;
      }

      DynamicMediaQueryRules.push_back(krys::move(rules));
    }

    DynamicContextStack.pop_back();
  }

  void RuleSetBuilder::MediaQueryCollector::AddRuleIfNeeded(const RuleData &ruleData) noexcept
  {
    if (DynamicContextStack.empty())
    {
      return;
    }

    auto &context = DynamicContextStack.back();
    context.AffectedRulePositions.push_back(ruleData.Position());
    if (context.AffectedRules.insert(&ruleData.StyleRule()).second)
    {
      context.AffectedRulesInOrder.push_back(ShareRef(ruleData.StyleRule()));
    }
  }
}
