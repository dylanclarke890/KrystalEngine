/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2012 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2013 Google Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Resolution/Rules/ScopeRuleSets.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/CSS/Animations/KeyframesRule.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQuery.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/PropertiesValuesApi/CustomPropertyRegistry.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css
{
  namespace
  {
    /// @brief Registers the at-rules a rule set builder returns with @p resolver, in their order.
    void RegisterAtRules(StyleResolver &resolver, const List<Ref<Rule>> &atRules) noexcept
    {
      bool isShadowTree = resolver.GetScopeType() == StyleResolver::ScopeType::ShadowTree;
      for (auto &atRule : atRules)
      {
        if (auto *fontFaceRule = DynamicDowncast<FontFaceRule>(*atRule))
        {
          resolver.Document().GetFontSelector().AddFontFaceRule(*fontFaceRule, false);
          resolver.InvalidateMatchedDeclarationsCache();
        }
        else if (auto *fontPaletteValuesRule = DynamicDowncast<FontPaletteValuesRule>(*atRule))
        {
          resolver.Document().GetFontSelector().AddFontPaletteValuesRule(*fontPaletteValuesRule);
          resolver.InvalidateMatchedDeclarationsCache();
        }
        else if (auto *fontFeatureValuesRule = DynamicDowncast<FontFeatureValuesRule>(*atRule))
        {
          resolver.Document().GetFontSelector().AddFontFeatureValuesRule(*fontFeatureValuesRule);
          resolver.InvalidateMatchedDeclarationsCache();
        }
        else if (auto *keyframesRule = DynamicDowncast<KeyframesRule>(*atRule))
        {
          resolver.AddKeyframeStyle(ShareRef(*keyframesRule));
        }
        else if (auto *counterStyleRule = DynamicDowncast<CounterStyleRule>(*atRule))
        {
          // FIXME: A shadow tree's counter styles should be registered for that tree, not dropped.
          if (!isShadowTree)
          {
            resolver.Document().StyleScope().GetCounterStyleRegistry().AddCounterStyle(
              counterStyleRule->Descriptors());
          }
        }
        else if (auto *propertyRule = DynamicDowncast<PropertyRule>(*atRule))
        {
          // "A @property is invalid if it occurs in a stylesheet inside of a shadow tree, and must be
          // ignored."
          // @see https://drafts.css-houdini.org/css-properties-values-api/#at-property-rule
          if (!isShadowTree)
          {
            resolver.Document().StyleScope().GetCustomPropertyRegistry().RegisterFromStylesheet(
              propertyRule->GetDescriptor());
          }
        }
      }
    }
  }

  namespace
  {
    template <typename TRules>
    KRYS_NODISCARD RefPtr<RuleSet> MakeRuleSet(const TRules &rules) noexcept
    {
      size_t size = rules.size();
      if (!size)
      {
        return nullptr;
      }
      auto ruleSet = RuleSet::Create();
      for (size_t i = 0; i < size; ++i)
      {
        ruleSet->AddRule(*rules[i].StyleRule, rules[i].SelectorIndex, rules[i].SelectorListIndex);
      }
      ruleSet->ShrinkToFit();
      return ruleSet;
    }

    template <typename TKey, typename TRuleFeatureVector, typename TRuleSetMap, typename TFeatureMap>
    const List<InvalidationRuleSet> *EnsureInvalidationRuleSets(const TKey &key, TRuleSetMap &ruleSetMap,
                                                                const TFeatureMap &ruleFeatures) noexcept
    {
      if (auto it = ruleSetMap.find(key); it != ruleSetMap.end())
      {
        return it->second.get();
      }

      auto &invalidationRuleSets = ruleSetMap[key];

      auto featuresIt = ruleFeatures.find(key);
      if (featuresIt == ruleFeatures.end())
      {
        return nullptr;
      }
      auto &features = *featuresIt->second;

      struct Builder
      {
        RefPtr<RuleSet> RuleSet;
        List<const SelectorList *> InvalidationSelectors;
        css::MatchElement MatchElement;
        css::IsNegation IsNegation;
      };

      List<Builder> builders;

      for (auto &feature : features)
      {
        auto it = std::ranges::find_if(builders,
                                       [&](const Builder &builder)
                                       {
                                         return builder.MatchElement == feature.MatchElement
                                                && builder.IsNegation == feature.IsNegation;
                                       });
        if (it == builders.end())
        {
          builders.push_back(Builder {
            .RuleSet = RuleSet::Create(),
            .InvalidationSelectors = {},
            .MatchElement = feature.MatchElement,
            .IsNegation = feature.IsNegation,
          });
          it = builders.end() - 1;
        }
        auto &builder = *it;

        builder.RuleSet->AddRule(*feature.StyleRule, feature.SelectorIndex, feature.SelectorListIndex);

        if constexpr (std::is_same_v<typename TRuleFeatureVector::value_type,
                                     RuleFeatureWithInvalidationSelector>)
        {
          auto alreadyContains = [&](const SelectorList &invalidationSelector)
          {
            constexpr auto maximumSearchCount = 8;
            auto count = 0;
            for (auto *existing : builder.InvalidationSelectors | std::views::reverse)
            {
              if (++count > maximumSearchCount)
              {
                break;
              }
              if (invalidationSelector == *existing)
              {
                return true;
              }
            }
            return false;
          };

          if (!alreadyContains(feature.InvalidationSelector))
          {
            builder.InvalidationSelectors.push_back(&feature.InvalidationSelector);
          }
        }
      }

      invalidationRuleSets = CreateUnique<List<InvalidationRuleSet>>();
      for (auto &builder : builders)
      {
        builder.RuleSet->ShrinkToFit();
        invalidationRuleSets->push_back(InvalidationRuleSet {
          .RuleSet = krys::move(builder.RuleSet),
          .InvalidationSelectors = SelectorList::Join(builder.InvalidationSelectors),
          .MatchElement = builder.MatchElement,
          .IsNegation = builder.IsNegation,
        });
      }
      return invalidationRuleSets.get();
    }
  }

  ScopeRuleSets::ScopeRuleSets(StyleResolver &styleResolver) noexcept
      : _authorStyle(RuleSet::Create()), _styleResolver(styleResolver)
  {
  }

  ScopeRuleSets::~ScopeRuleSets() noexcept
  {
    krys_assert(!_isInvalidatingStyleWithRuleSets);
  }

  RuleSet *ScopeRuleSets::UserAgentMediaQueryStyle() const noexcept
  {
    UpdateUserAgentMediaQueryStyleIfNeeded();
    return _userAgentMediaQueryStyle.get();
  }

  void ScopeRuleSets::UpdateUserAgentMediaQueryStyleIfNeeded() const noexcept
  {
    // Loading a user agent sheet builds new document media rules.
    auto &userAgentRules = UserAgentRules::Singleton();
    if (_userAgentMediaQueryStyle && _userAgentMediaQueryStyleVersion == userAgentRules.Version())
    {
      return;
    }
    _userAgentMediaQueryStyleVersion = userAgentRules.Version();

    // Media queries on user agent sheet need to evaluated in document context. They behave like author sheets
    // in this respect.
    auto &mediaQueryEvaluator = _styleResolver.MediaQueryEvaluator();
    _userAgentMediaQueryStyle = RuleSet::Create();
    RuleSetBuilder builder(*_userAgentMediaQueryStyle, mediaQueryEvaluator);
    builder.AddSheet(userAgentRules.DocumentMediaRules());
    RegisterAtRules(_styleResolver, builder.Finish());
  }

  RuleSet *ScopeRuleSets::UserStyle() const noexcept
  {
    if (_usesSharedUserStyle)
    {
      return _styleResolver.Document().StyleScope().GetResolver().RuleSets().UserStyle();
    }
    return _userStyle.get();
  }

  RuleSet *ScopeRuleSets::StyleForDeclarationOrigin(DeclarationOrigin origin) noexcept
  {
    switch (origin)
    {
      case DeclarationOrigin::Author:    return _authorStyle.get();
      case DeclarationOrigin::User:      return UserStyle();
      case DeclarationOrigin::UserAgent: return UserAgentMediaQueryStyle();
    }
    krys_debug_assert(false);
    return nullptr;
  }

  void ScopeRuleSets::InitializeUserStyle() noexcept
  {
    auto userStyle = RuleSet::Create();

    // FIXME: Add the rules of the page user style sheet and the injected and document user style sheets, once
    // there are user style sheets (ExtensionStyleSheets).

    if (userStyle->RuleCount() > 0)
    {
      _userStyle = krys::move(userStyle);
    }
  }

  void ScopeRuleSets::ResetAuthorStyle() noexcept
  {
    _isAuthorStyleDefined = true;
    _authorStyle = RuleSet::Create();
  }

  void ScopeRuleSets::ResetUserAgentMediaQueryStyle() noexcept
  {
    _userAgentMediaQueryStyle = nullptr;
  }

  bool ScopeRuleSets::HasViewportDependentMediaQueries() const noexcept
  {
    if (_authorStyle->HasViewportDependentMediaQueries())
    {
      return true;
    }
    if (_userStyle && _userStyle->HasViewportDependentMediaQueries())
    {
      return true;
    }
    if (_userAgentMediaQueryStyle && _userAgentMediaQueryStyle->HasViewportDependentMediaQueries())
    {
      return true;
    }

    return false;
  }

  bool ScopeRuleSets::HasContainerQueries() const noexcept
  {
    if (_authorStyle->HasContainerQueries())
    {
      return true;
    }
    if (_userStyle && _userStyle->HasContainerQueries())
    {
      return true;
    }
    if (_userAgentMediaQueryStyle && _userAgentMediaQueryStyle->HasContainerQueries())
    {
      return true;
    }

    return false;
  }

  bool ScopeRuleSets::HasScopeRules() const noexcept
  {
    if (_authorStyle->HasScopeRules())
    {
      return true;
    }
    if (_userStyle && _userStyle->HasScopeRules())
    {
      return true;
    }
    if (_userAgentMediaQueryStyle && _userAgentMediaQueryStyle->HasScopeRules())
    {
      return true;
    }

    return false;
  }

  bool ScopeRuleSets::MediaQueryResultsChanged(const mq::MediaQueryEvaluator &evaluator) noexcept
  {
    auto changed = [&](const RuleSet *ruleSet)
    {
      return ruleSet && ruleSet->MediaQueryResultsChanged(evaluator);
    };
    return changed(&AuthorStyle()) || changed(UserStyle()) || changed(UserAgentMediaQueryStyle());
  }

  void ScopeRuleSets::AppendAuthorStyleSheets(Span<const RefPtr<CSSStyleSheet>> styleSheets,
                                              const mq::MediaQueryEvaluator &mediaQueryEvaluator) noexcept
  {
    {
      // Shrinking copies every bucket, so only a rule set built from scratch is shrunk; appending to one
      // keeps the spare capacity for the next append.
      auto shrinkToFit =
        _authorStyle->RuleCount() ? RuleSetBuilder::ShrinkToFit::No : RuleSetBuilder::ShrinkToFit::Yes;
      RuleSetBuilder builder(*_authorStyle, mediaQueryEvaluator);

      RefPtr<CSSStyleSheet> previous;
      for (auto &cssSheet : styleSheets)
      {
        krys_debug_assert(!cssSheet->Disabled());

        // In some cases, we have many identical <style> tags. To avoid pathological behavior, we check the
        // one-previous <style> and skip adding a new one when the content is exact same to the previous one.
        if (previous)
        {
          if (&previous->Contents() == &cssSheet->Contents() && previous->MediaQueries().empty()
              && cssSheet->MediaQueries().empty())
          {
            continue;
          }
        }

        builder.AddSheet(cssSheet->Contents(), cssSheet->MediaQueries());

        previous = cssSheet;
      }
      RegisterAtRules(_styleResolver, builder.Finish(shrinkToFit));
    }

    CollectFeatures();
  }

  void ScopeRuleSets::CollectFeatures() const noexcept
  {
    krys_assert(!_isInvalidatingStyleWithRuleSets);

    _features.Clear();
    auto &userAgentRules = UserAgentRules::Singleton();
    _features.Add(userAgentRules.ScreenRules().Features());
    _defaultStyleVersionOnFeatureCollection = userAgentRules.Version();

    if (auto *userAgentMediaQueryStyle = UserAgentMediaQueryStyle())
    {
      _features.Add(userAgentMediaQueryStyle->Features());
    }

    if (_authorStyle)
    {
      _features.Add(_authorStyle->Features());
    }
    if (auto *userStyle = UserStyle())
    {
      _features.Add(userStyle->Features());
    }
    for (auto &attributeName : _contentAttributeNames)
    {
      _features.RegisterContentAttribute(attributeName);
    }

    _scopeBreakingHasPseudoClassInvalidationRuleSet = MakeRuleSet(_features.ScopeBreakingHasPseudoClassRules);

    _idInvalidationRuleSets.clear();
    _classInvalidationRuleSets.clear();
    _attributeInvalidationRuleSets.clear();
    _pseudoClassInvalidationRuleSets.clear();
    _hasPseudoClassInvalidationRuleSets.clear();

    _customPropertyNamesInStyleContainerQueries = null;
    _cachedSelectorsForStyleAttribute = null;

    _features.ShrinkToFit();
  }

  void ScopeRuleSets::RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept
  {
    if (_contentAttributeNames.insert(attributeName).second)
    {
      _features.RegisterContentAttribute(attributeName);
    }
  }

  const List<InvalidationRuleSet> *
    ScopeRuleSets::IdInvalidationRuleSets(const CSSOMStringAtom &id) const noexcept
  {
    return EnsureInvalidationRuleSets<CSSOMStringAtom, RuleFeatureVector>(id, _idInvalidationRuleSets,
                                                                          _features.IdRules);
  }

  const List<InvalidationRuleSet> *
    ScopeRuleSets::ClassInvalidationRuleSets(const CSSOMStringAtom &className) const noexcept
  {
    return EnsureInvalidationRuleSets<CSSOMStringAtom, RuleFeatureVector>(
      className, _classInvalidationRuleSets, _features.ClassRules);
  }

  const List<InvalidationRuleSet> *
    ScopeRuleSets::AttributeInvalidationRuleSets(const CSSOMStringAtom &attributeName) const noexcept
  {
    return EnsureInvalidationRuleSets<CSSOMStringAtom, List<RuleFeatureWithInvalidationSelector>>(
      attributeName, _attributeInvalidationRuleSets, _features.AttributeRules);
  }

  const List<InvalidationRuleSet> *ScopeRuleSets::PseudoClassInvalidationRuleSets(
    const PseudoClassInvalidationKey &pseudoClassKey) const noexcept
  {
    return EnsureInvalidationRuleSets<PseudoClassInvalidationKey, RuleFeatureVector>(
      pseudoClassKey, _pseudoClassInvalidationRuleSets, _features.PseudoClassRules);
  }

  const List<InvalidationRuleSet> *
    ScopeRuleSets::HasPseudoClassInvalidationRuleSets(const PseudoClassInvalidationKey &key) const noexcept
  {
    return EnsureInvalidationRuleSets<PseudoClassInvalidationKey, List<RuleFeatureWithInvalidationSelector>>(
      key, _hasPseudoClassInvalidationRuleSets, _features.HasPseudoClassRules);
  }

  const HashSet<CSSOMStringAtom> &ScopeRuleSets::CustomPropertyNamesInStyleContainerQueries() const noexcept
  {
    if (!_customPropertyNamesInStyleContainerQueries)
    {
      HashSet<CSSOMStringAtom> propertyNames;

      auto collectPropertyNames = [&](RuleSet *ruleSet)
      {
        if (!ruleSet)
        {
          return;
        }
        for (auto &rule : ruleSet->ContainerQueryRules())
        {
          for (const auto &query : rule->ContainerQueries())
          {
            mq::TraverseFeatures(query.Condition,
                                 [&](const mq::Feature &containerFeature)
                                 {
                                   if (css::IsCustomPropertyName(containerFeature.Name.View()))
                                   {
                                     propertyNames.insert(containerFeature.Name);
                                   }
                                 });
          }
        }
      };

      collectPropertyNames(&AuthorStyle());
      collectPropertyNames(UserStyle());

      _customPropertyNamesInStyleContainerQueries = krys::move(propertyNames);
    }
    return *_customPropertyNamesInStyleContainerQueries;
  }

  SelectorsForStyleAttribute ScopeRuleSets::GetSelectorsForStyleAttribute() const noexcept
  {
    auto compute = [&]
    {
      auto *ruleSets = AttributeInvalidationRuleSets(u8"style");
      if (!ruleSets)
      {
        return SelectorsForStyleAttribute::None;
      }
      for (auto &ruleSet : *ruleSets)
      {
        if (ruleSet.MatchElement != css::MatchElement::Subject)
        {
          return SelectorsForStyleAttribute::NonSubjectPosition;
        }
      }
      return SelectorsForStyleAttribute::SubjectPositionOnly;
    };

    if (!_cachedSelectorsForStyleAttribute)
    {
      _cachedSelectorsForStyleAttribute = compute();
    }

    return *_cachedSelectorsForStyleAttribute;
  }

  bool ScopeRuleSets::HasMatchingUserOrAuthorStyle(const Func<bool(RuleSet &)> &predicate) noexcept
  {
    if (_authorStyle && predicate(*_authorStyle))
    {
      return true;
    }

    if (auto *userStyle = UserStyle(); userStyle && predicate(*userStyle))
    {
      return true;
    }

    return false;
  }
}
