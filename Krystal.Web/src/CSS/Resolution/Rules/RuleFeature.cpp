/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2012, 2014 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Resolution/Rules/RuleFeature.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleData.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool IsSiblingOrSubject(MatchElement matchElement) noexcept
    {
      switch (matchElement)
      {
        case MatchElement::Subject:
        case MatchElement::IndirectSibling:
        case MatchElement::DirectSibling:
        case MatchElement::AnySibling:
        case MatchElement::HasSibling:
        case MatchElement::HasAnySibling:
        case MatchElement::Host:
        case MatchElement::HostChild:            return true;
        case MatchElement::Parent:
        case MatchElement::Ancestor:
        case MatchElement::ParentSibling:
        case MatchElement::AncestorSibling:
        case MatchElement::ParentAnySibling:
        case MatchElement::AncestorAnySibling:
        case MatchElement::HasChild:
        case MatchElement::HasDescendant:
        case MatchElement::HasSiblingDescendant:
        case MatchElement::HasChildParent:
        case MatchElement::HasChildAncestor:
        case MatchElement::HasDescendantParent:
        case MatchElement::HasNonSubject:
        case MatchElement::HasScopeBreaking:     return false;
      }
      krys_debug_assert(false);
      return false;
    }

    KRYS_NODISCARD MatchElement ComputeNextMatchElement(MatchElement matchElement,
                                                        SelectorRelation relation) noexcept
    {
      krys_debug_assert(!IsHasPseudoClassMatchElement(matchElement));

      if (IsSiblingOrSubject(matchElement))
      {
        switch (relation)
        {
          case SelectorRelation::Compounding: return matchElement;
          case SelectorRelation::Descendant:  return MatchElement::Ancestor;
          case SelectorRelation::Child:       return MatchElement::Parent;
          case SelectorRelation::SubsequentSibling:
            if (matchElement == MatchElement::AnySibling)
            {
              return MatchElement::AnySibling;
            }
            return MatchElement::IndirectSibling;
          case SelectorRelation::NextSibling:
            if (matchElement == MatchElement::AnySibling)
            {
              return MatchElement::AnySibling;
            }
            return matchElement == MatchElement::Subject ? MatchElement::DirectSibling
                                                         : MatchElement::IndirectSibling;
          case SelectorRelation::ShadowDescendant:
          case SelectorRelation::ShadowPartDescendant: return MatchElement::Host;
          case SelectorRelation::ShadowSlotted:        return MatchElement::HostChild;
        }
      }
      switch (relation)
      {
        case SelectorRelation::Compounding: return matchElement;
        case SelectorRelation::Descendant:
        case SelectorRelation::Child:       return MatchElement::Ancestor;
        case SelectorRelation::SubsequentSibling:
        case SelectorRelation::NextSibling:
          return matchElement == MatchElement::Parent ? MatchElement::ParentSibling
                                                      : MatchElement::AncestorSibling;
        case SelectorRelation::ShadowDescendant:
        case SelectorRelation::ShadowPartDescendant: return MatchElement::Host;
        case SelectorRelation::ShadowSlotted:        return MatchElement::HostChild;
      }
      krys_debug_assert(false);
      return matchElement;
    }

    KRYS_NODISCARD bool IsScopeBreaking(MatchElement matchElement) noexcept
    {
      switch (matchElement)
      {
        case MatchElement::HasAnySibling:
        case MatchElement::HasScopeBreaking:     return true;
        case MatchElement::Subject:
        case MatchElement::IndirectSibling:
        case MatchElement::DirectSibling:
        case MatchElement::AnySibling:
        case MatchElement::HasSibling:
        case MatchElement::Host:
        case MatchElement::HostChild:
        case MatchElement::Parent:
        case MatchElement::Ancestor:
        case MatchElement::ParentSibling:
        case MatchElement::AncestorSibling:
        case MatchElement::ParentAnySibling:
        case MatchElement::AncestorAnySibling:
        case MatchElement::HasChild:
        case MatchElement::HasDescendant:
        case MatchElement::HasSiblingDescendant:
        case MatchElement::HasChildParent:
        case MatchElement::HasChildAncestor:
        case MatchElement::HasDescendantParent:
        case MatchElement::HasNonSubject:        return false;
      }
      krys_debug_assert(false);
      return false;
    }

    KRYS_NODISCARD MatchElement ComputeNextHasPseudoClassMatchElement(MatchElement matchElement,
                                                                      SelectorRelation relation,
                                                                      CanBreakScope canBreakScope) noexcept
    {
      krys_debug_assert(IsHasPseudoClassMatchElement(matchElement));

      if (canBreakScope == CanBreakScope::No)
      {
        return matchElement;
      }

      // `:has(:is(foo bar))` can be affected by changes outside the :has scope.
      if (relation == SelectorRelation::Descendant || relation == SelectorRelation::Child)
      {
        // However, for `:has(> :is(.x > .y))`, the child combinator (>) inside :is() is still scoped to the
        // direct child's tree. The parent in the relationship must be the direct child itself, which is
        // within the :has(>) scope. Only descendant combinators can reach outside this scope (to ancestors of
        // the subject element).
        if (matchElement == MatchElement::HasChild && relation == SelectorRelation::Child)
        {
          return matchElement;
        }
        return MatchElement::HasScopeBreaking;
      }

      if (relation == SelectorRelation::SubsequentSibling || relation == SelectorRelation::NextSibling)
      {
        // `:has(~ :is(.x ~ .y))` must look at previous siblings of the :scope scope too.
        if (matchElement == MatchElement::HasSibling)
        {
          return MatchElement::HasAnySibling;
        }
        // `:has(~ :is(.x ~ .y)) .z` must be treated as scope breaking, rather than HasAnySibling like the
        // previous case.
        if (matchElement == MatchElement::HasNonSubject)
        {
          return MatchElement::HasScopeBreaking;
        }
      }

      return matchElement;
    }

    KRYS_NODISCARD MatchElement ComputeSubSelectorMatchElement(MatchElement matchElement,
                                                               const Selector &selector,
                                                               const Selector &childSelector) noexcept
    {
      if (selector.Match() == SelectorMatch::PseudoClass)
      {
        auto type = selector.PseudoClass();
        // For :nth-child(n of .some-subselector) where an element change may affect other elements similar to
        // sibling combinators.
        if (type == SelectorPseudoClass::NthChild || type == SelectorPseudoClass::NthLastChild)
        {
          if (matchElement == MatchElement::Parent)
          {
            return MatchElement::ParentAnySibling;
          }
          if (matchElement == MatchElement::Ancestor)
          {
            return MatchElement::AncestorAnySibling;
          }
          return MatchElement::AnySibling;
        }

        // Similarly for :host().
        if (type == SelectorPseudoClass::Host)
        {
          return MatchElement::Host;
        }

        if (type == SelectorPseudoClass::Has)
        {
          auto hasSelectorMatchElement = ComputeHasPseudoClassMatchElement(childSelector);
          if (hasSelectorMatchElement == MatchElement::HasChild)
          {
            // :has(> .changed) > .subject
            if (matchElement == MatchElement::Parent)
            {
              return MatchElement::HasChildParent;
            }
            // :has(> .changed) .subject
            if (matchElement == MatchElement::Ancestor)
            {
              return MatchElement::HasChildAncestor;
            }
          }
          if (hasSelectorMatchElement == MatchElement::HasDescendant)
          {
            if (matchElement == MatchElement::Parent)
            {
              return MatchElement::HasDescendantParent;
            }
          }
          if (matchElement != MatchElement::Subject)
          {
            return MatchElement::HasNonSubject;
          }
          return hasSelectorMatchElement;
        }
      }
      if (selector.Match() == SelectorMatch::PseudoElement)
      {
        // Similarly for ::slotted().
        if (selector.PseudoElement() == SelectorPseudoElement::Slotted)
        {
          return MatchElement::Host;
        }
      }

      return matchElement;
    }

    KRYS_NODISCARD PseudoClassInvalidationKey
      MakePseudoClassInvalidationKey(SelectorPseudoClass pseudoClass, const Selector &selector) noexcept
    {
      CSSOMStringAtom attributeName = null;
      CSSOMStringAtom className = null;
      CSSOMStringAtom tagName = null;
      for (auto *simpleSelector = selector.LastInCompoundSelector(); simpleSelector;
           simpleSelector = simpleSelector->PrecedingComplexSelectorComponent())
      {
        if (simpleSelector->Match() == SelectorMatch::Id)
        {
          return css::MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Id,
                                                     simpleSelector->Value());
        }

        if (simpleSelector->Match() == SelectorMatch::Class && className == null)
        {
          className = simpleSelector->Value();
        }

        if (simpleSelector->Match() == SelectorMatch::Type)
        {
          tagName = simpleSelector->TagLocalNameLower();
        }

        if (simpleSelector->IsAttributeSelector()
            && !UnlikelyToHaveSelectorForAttribute(simpleSelector->Attribute().LocalNameLower()))
        {
          attributeName = simpleSelector->Attribute().LocalNameLower();
        }

        if (simpleSelector->Relation() != SelectorRelation::Compounding)
        {
          break;
        }
      }
      if (!attributeName.View().empty())
      {
        return css::MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Attribute,
                                                   attributeName);
      }
      if (!className.View().empty())
      {
        return css::MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Class, className);
      }
      if (!tagName.View().empty() && tagName != dom::StarAtom())
      {
        return css::MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Tag, tagName);
      }
      return css::MakePseudoClassInvalidationKey(pseudoClass, InvalidationKeyType::Universal);
    }
  }

  bool IsHasPseudoClassMatchElement(MatchElement matchElement) noexcept
  {
    switch (matchElement)
    {
      case MatchElement::HasChild:
      case MatchElement::HasDescendant:
      case MatchElement::HasSibling:
      case MatchElement::HasSiblingDescendant:
      case MatchElement::HasAnySibling:
      case MatchElement::HasNonSubject:
      case MatchElement::HasScopeBreaking:     return true;
      default:                                 return false;
    }
  }

  MatchElement ComputeHasPseudoClassMatchElement(const Selector &hasSelector) noexcept
  {
    auto hasMatchElement = MatchElement::Subject;
    for (auto *simpleSelector = &hasSelector; simpleSelector->PrecedingComplexSelectorComponent();
         simpleSelector = simpleSelector->PrecedingComplexSelectorComponent())
    {
      hasMatchElement = ComputeNextMatchElement(hasMatchElement, simpleSelector->Relation());
    }

    switch (hasMatchElement)
    {
      case MatchElement::Parent:
      case MatchElement::Subject:              return MatchElement::HasChild;
      case MatchElement::Ancestor:             return MatchElement::HasDescendant;
      case MatchElement::IndirectSibling:
      case MatchElement::DirectSibling:
      case MatchElement::AnySibling:           return MatchElement::HasSibling;
      case MatchElement::ParentSibling:
      case MatchElement::AncestorSibling:
      case MatchElement::ParentAnySibling:
      case MatchElement::AncestorAnySibling:   return MatchElement::HasSiblingDescendant;
      case MatchElement::HasChild:
      case MatchElement::HasDescendant:
      case MatchElement::HasSibling:
      case MatchElement::HasSiblingDescendant:
      case MatchElement::HasAnySibling:
      case MatchElement::HasChildParent:
      case MatchElement::HasChildAncestor:
      case MatchElement::HasDescendantParent:
      case MatchElement::HasNonSubject:
      case MatchElement::HasScopeBreaking:
      case MatchElement::Host:
      case MatchElement::HostChild:            krys_debug_assert(false); break;
    }
    return MatchElement::HasChild;
  }

  RuleAndSelector::RuleAndSelector(const RuleData &ruleData) noexcept
      : StyleRule(ShareRefPtr(&ruleData.StyleRule())),
        SelectorIndex(static_cast<uint16>(ruleData.SelectorIndex())),
        SelectorListIndex(static_cast<uint16>(ruleData.SelectorListIndex()))
  {
    krys_debug_assert(SelectorIndex == ruleData.SelectorIndex());
    krys_debug_assert(SelectorListIndex == ruleData.SelectorListIndex());
  }

  const Selector &RuleAndSelector::Selector() const noexcept
  {
    return *StyleRule->GetSelectorList().SelectorComponentAt(SelectorIndex);
  }

  RuleFeature::RuleFeature(const RuleData &ruleData, css::MatchElement matchElement,
                           css::IsNegation isNegation) noexcept
      : RuleAndSelector(ruleData), MatchElement(matchElement), IsNegation(isNegation)
  {
  }

  RuleFeatureWithInvalidationSelector::RuleFeatureWithInvalidationSelector(
    const RuleData &ruleData, css::MatchElement matchElement, css::IsNegation isNegation,
    SelectorList &&invalidationSelector) noexcept
      : RuleFeature(ruleData, matchElement, isNegation),
        InvalidationSelector(krys::move(invalidationSelector))
  {
  }

  SelectorDeduplicationKey::SelectorDeduplicationKey(const css::Selector &selector) noexcept
      : Selector(&selector), CachedHash(css::HashComplexSelector(
                               selector, ComplexSelectorsEqualMode::IgnoreNonElementBackedPseudoElements))
  {
  }

  bool SelectorDeduplicationKey::operator==(const SelectorDeduplicationKey &other) const noexcept
  {
    // Selectors like '.foo' and '.foo::before' are equal for invalidation as they both invalidate the
    // generating element.
    return css::ComplexSelectorsEqual(*Selector, *other.Selector,
                                      ComplexSelectorsEqualMode::IgnoreNonElementBackedPseudoElements);
  }

  DoesBreakScope RuleFeatureSet::RecursivelyCollectFeaturesFromSelector(
    SelectorFeatures &selectorFeatures, const Selector &firstSelector, MatchElement matchElement,
    IsNegation isNegation, CanBreakScope allComponentsCanBreakScope) noexcept
  {
    auto doesBreakScope = DoesBreakScope::No;
    const Selector *selector = &firstSelector;
    while (true)
    {
      auto canBreakScope = allComponentsCanBreakScope;
      if (selector->Match() == SelectorMatch::Id)
      {
        IdsInRules.insert(selector->Value());
        if (matchElement == MatchElement::Parent || matchElement == MatchElement::Ancestor)
        {
          IdsMatchingAncestorsInRules.insert(selector->Value());
        }
        else if (IsHasPseudoClassMatchElement(matchElement) || matchElement == MatchElement::AnySibling
                 || matchElement == MatchElement::Host || matchElement == MatchElement::HostChild)
        {
          selectorFeatures.Ids.emplace_back(selector, matchElement, isNegation);
        }
      }
      else if (selector->Match() == SelectorMatch::Class)
      {
        selectorFeatures.Classes.emplace_back(selector, matchElement, isNegation);
      }
      else if (selector->IsAttributeSelector())
      {
        AttributeLowercaseLocalNamesInRules.insert(selector->Attribute().LocalNameLower());
        AttributeLocalNamesInRules.insert(selector->Attribute().LocalName());
        selectorFeatures.Attributes.emplace_back(selector, matchElement, isNegation);
      }
      else if (selector->Match() == SelectorMatch::PseudoElement)
      {
        // Don't put anything here as selectors that differ by pseudo-element only are collected only once.
        // Pseudo-elements are handled in CollectPseudoElementFeatures.
      }
      else if (selector->Match() == SelectorMatch::PseudoClass)
      {
        bool isLogicalCombination = css::IsLogicalCombinationPseudoClass(selector->PseudoClass());
        if (!isLogicalCombination)
        {
          selectorFeatures.PseudoClasses.emplace_back(selector, matchElement, isNegation);
        }

        // Check for the :has(:is(foo bar)) case. In this case `foo` can match elements outside the :has()
        // scope.
        if (isLogicalCombination && IsHasPseudoClassMatchElement(matchElement))
        {
          canBreakScope = CanBreakScope::Yes;
        }
      }

      if (const SelectorList *selectorList = selector->SubSelectors())
      {
        auto subSelectorIsNegation = isNegation;
        if (selector->Match() == SelectorMatch::PseudoClass
            && selector->PseudoClass() == SelectorPseudoClass::Not)
        {
          subSelectorIsNegation = isNegation == IsNegation::No ? IsNegation::Yes : IsNegation::No;
        }

        for (auto &subSelector : *selectorList)
        {
          auto subSelectorMatchElement = ComputeSubSelectorMatchElement(matchElement, *selector, subSelector);
          auto pseudoClassDoesBreakScope = RecursivelyCollectFeaturesFromSelector(
            selectorFeatures, subSelector, subSelectorMatchElement, subSelectorIsNegation, canBreakScope);
          if (selector->Match() == SelectorMatch::PseudoClass
              && selector->PseudoClass() == SelectorPseudoClass::Has)
          {
            selectorFeatures.HasPseudoClasses.emplace_back(&subSelector, subSelectorMatchElement, isNegation,
                                                           pseudoClassDoesBreakScope);
          }
          if (pseudoClassDoesBreakScope == DoesBreakScope::Yes)
          {
            doesBreakScope = DoesBreakScope::Yes;
          }
        }
      }

      if (!selector->PrecedingComplexSelectorComponent())
      {
        break;
      }

      matchElement = [&]
      {
        if (IsHasPseudoClassMatchElement(matchElement))
        {
          return ComputeNextHasPseudoClassMatchElement(matchElement, selector->Relation(),
                                                       allComponentsCanBreakScope);
        }
        return ComputeNextMatchElement(matchElement, selector->Relation());
      }();

      if (IsScopeBreaking(matchElement))
      {
        doesBreakScope = DoesBreakScope::Yes;
      }

      selector = selector->PrecedingComplexSelectorComponent();
    };

    return doesBreakScope;
  }

  PseudoClassInvalidationKey MakePseudoClassInvalidationKey(SelectorPseudoClass pseudoClass,
                                                            InvalidationKeyType keyType,
                                                            const CSSOMStringAtom &keyString) noexcept
  {
    krys_debug_assert(keyType != InvalidationKeyType::Universal || keyString == dom::StarAtom());
    return {ToUnderlying(pseudoClass), static_cast<uint8>(keyType), keyString};
  }

  PseudoClassInvalidationKey MakePseudoClassInvalidationKey(SelectorPseudoClass pseudoClass,
                                                            InvalidationKeyType keyType) noexcept
  {
    return MakePseudoClassInvalidationKey(pseudoClass, keyType, dom::StarAtom());
  }

  bool UnlikelyToHaveSelectorForAttribute(const CSSOMStringAtom &name) noexcept
  {
    return name.View() == u8"class" || name.View() == u8"id" || name.View() == u8"style";
  }

  void RuleFeatureSet::CollectFeatures(CollectionContext &collectionContext, const RuleData &ruleData,
                                       const List<Ref<const ScopeRule>> &scopeRules) noexcept
  {
    SelectorFeatures selectorFeatures;

    bool firstSeen =
      collectionContext.SelectorDeduplicationSet.insert(SelectorDeduplicationKey(*ruleData.Selector()))
        .second;
    if (firstSeen)
    {
      RecursivelyCollectFeaturesFromSelector(selectorFeatures, *ruleData.Selector());
    }
    if (ruleData.CanMatchPseudoElement())
    {
      CollectPseudoElementFeatures(ruleData);
    }

    for (auto &scopeRule : scopeRules)
    {
      auto collectSelectorList = [&](const SelectorList &selectorList)
      {
        if (!selectorList.IsEmpty())
        {
          for (auto &subSelector : selectorList)
          {
            RecursivelyCollectFeaturesFromSelector(selectorFeatures, subSelector, MatchElement::Ancestor);
            RecursivelyCollectFeaturesFromSelector(selectorFeatures, subSelector, MatchElement::Subject);
          }
        }
      };
      collectSelectorList(scopeRule->ScopeStart());
      collectSelectorList(scopeRule->ScopeEnd());
    }

    if (ruleData.UsedRuleTypes().contains(UsedRuleType::StartingStyle))
    {
      HasStartingStyleRules = true;
    }

    auto addToMap = [&](auto &map, auto &entries, HashSet<CSSOMStringAtom> *hostAffectingNames)
    {
      for (auto &entry : entries)
      {
        auto &[selector, matchElement, isNegation] = entry;
        auto &name = selector->Value();
        auto &featureVector = map[name];
        if (!featureVector)
        {
          featureVector = CreateUnique<RuleFeatureVector>();
        }
        featureVector->emplace_back(ruleData, matchElement, isNegation);

        SetUsesMatchElement(matchElement);

        if (hostAffectingNames && matchElement == MatchElement::Host)
        {
          hostAffectingNames->insert(name);
        }
      }
    };

    addToMap(IdRules, selectorFeatures.Ids, nullptr);
    addToMap(ClassRules, selectorFeatures.Classes, &ClassesAffectingHost);

    for (auto &entry : selectorFeatures.Attributes)
    {
      auto &[selector, matchElement, isNegation] = entry;
      auto &featureVector = AttributeRules[selector->Attribute().LocalNameLower()];
      if (!featureVector)
      {
        featureVector = CreateUnique<List<RuleFeatureWithInvalidationSelector>>();
      }
      featureVector->emplace_back(ruleData, matchElement, isNegation, SelectorList::CopySimple(*selector));
      if (matchElement == MatchElement::Host)
      {
        AttributesAffectingHost.insert(selector->Attribute().LocalNameLower());
      }
      SetUsesMatchElement(matchElement);
    }

    for (auto &entry : selectorFeatures.PseudoClasses)
    {
      auto &[selector, matchElement, isNegation] = entry;
      auto &featureVector =
        PseudoClassRules[MakePseudoClassInvalidationKey(selector->PseudoClass(), *selector)];
      if (!featureVector)
      {
        featureVector = CreateUnique<RuleFeatureVector>();
      }
      featureVector->emplace_back(ruleData, matchElement, isNegation);
      if (matchElement == MatchElement::Host)
      {
        PseudoClassesAffectingHost.insert(selector->PseudoClass());
      }
      PseudoClasses.insert(selector->PseudoClass());
      SetUsesMatchElement(matchElement);
    }

    for (auto &entry : selectorFeatures.HasPseudoClasses)
    {
      auto &[selector, matchElement, isNegation, doesBreakScope] = entry;
      // The selector argument points to a selector inside :has() selector list instead of :has() itself.
      auto &featureVector =
        HasPseudoClassRules[MakePseudoClassInvalidationKey(SelectorPseudoClass::Has, *selector)];
      if (!featureVector)
      {
        featureVector = CreateUnique<List<RuleFeatureWithInvalidationSelector>>();
      }
      featureVector->emplace_back(ruleData, matchElement, isNegation, SelectorList::CopyComplex(*selector));

      if (doesBreakScope == DoesBreakScope::Yes)
      {
        ScopeBreakingHasPseudoClassRules.emplace_back(ruleData);
      }

      SetUsesMatchElement(matchElement);
    }
  }

  void RuleFeatureSet::CollectPseudoElementFeatures(const RuleData &ruleData) noexcept
  {
    krys_debug_assert(ruleData.CanMatchPseudoElement());
    auto &selector = *ruleData.Selector();

    for (auto *simpleSelector = &selector; simpleSelector;
         simpleSelector = simpleSelector->PrecedingCompoundSelectorComponent())
    {
      if (simpleSelector->Match() != SelectorMatch::PseudoElement)
      {
        continue;
      }

      switch (simpleSelector->PseudoElement())
      {
        case SelectorPseudoElement::FirstLine:   UsesFirstLineRules = true; continue;
        case SelectorPseudoElement::FirstLetter: UsesFirstLetterRules = true; continue;
        default:                                 continue;
      }
    }
  }

  void RuleFeatureSet::Add(const RuleFeatureSet &other) noexcept
  {
    IdsInRules.insert(other.IdsInRules.begin(), other.IdsInRules.end());
    IdsMatchingAncestorsInRules.insert(other.IdsMatchingAncestorsInRules.begin(),
                                       other.IdsMatchingAncestorsInRules.end());
    AttributeLowercaseLocalNamesInRules.insert(other.AttributeLowercaseLocalNamesInRules.begin(),
                                               other.AttributeLowercaseLocalNamesInRules.end());
    AttributeLocalNamesInRules.insert(other.AttributeLocalNamesInRules.begin(),
                                      other.AttributeLocalNamesInRules.end());
    ContentAttributeNamesInRules.insert(other.ContentAttributeNamesInRules.begin(),
                                        other.ContentAttributeNamesInRules.end());

    auto addMap = [&](auto &map, auto &otherMap)
    {
      for (auto &[key, value] : otherMap)
      {
        auto &features = map[key];
        if (!features)
        {
          features = CreateUnique<std::decay_t<decltype(*value)>>();
        }
        features->insert(features->end(), value->begin(), value->end());
      }
    };

    addMap(IdRules, other.IdRules);

    addMap(ClassRules, other.ClassRules);
    ClassesAffectingHost.insert(other.ClassesAffectingHost.begin(), other.ClassesAffectingHost.end());

    addMap(AttributeRules, other.AttributeRules);
    AttributesAffectingHost.insert(other.AttributesAffectingHost.begin(),
                                   other.AttributesAffectingHost.end());

    addMap(PseudoClassRules, other.PseudoClassRules);
    PseudoClassesAffectingHost.insert(other.PseudoClassesAffectingHost.begin(),
                                      other.PseudoClassesAffectingHost.end());
    PseudoClasses.insert(other.PseudoClasses.begin(), other.PseudoClasses.end());

    addMap(HasPseudoClassRules, other.HasPseudoClassRules);
    ScopeBreakingHasPseudoClassRules.insert(ScopeBreakingHasPseudoClassRules.end(),
                                            other.ScopeBreakingHasPseudoClassRules.begin(),
                                            other.ScopeBreakingHasPseudoClassRules.end());

    for (size_t i = 0; i < UsedMatchElements.size(); ++i)
    {
      UsedMatchElements[i] = UsedMatchElements[i] || other.UsedMatchElements[i];
    }

    UsesFirstLineRules = UsesFirstLineRules || other.UsesFirstLineRules;
    UsesFirstLetterRules = UsesFirstLetterRules || other.UsesFirstLetterRules;
    HasStartingStyleRules = HasStartingStyleRules || other.HasStartingStyleRules;
  }

  void RuleFeatureSet::RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept
  {
    ContentAttributeNamesInRules.insert(attributeName.ToASCIILower());
    AttributeLowercaseLocalNamesInRules.insert(attributeName);
    AttributeLocalNamesInRules.insert(attributeName);
  }

  void RuleFeatureSet::Clear() noexcept
  {
    IdsInRules.clear();
    IdsMatchingAncestorsInRules.clear();
    AttributeLowercaseLocalNamesInRules.clear();
    AttributeLocalNamesInRules.clear();
    ContentAttributeNamesInRules.clear();
    IdRules.clear();
    ClassRules.clear();
    HasPseudoClassRules.clear();
    ScopeBreakingHasPseudoClassRules.clear();
    ClassesAffectingHost.clear();
    AttributeRules.clear();
    AttributesAffectingHost.clear();
    PseudoClassRules.clear();
    PseudoClassesAffectingHost.clear();
    PseudoClasses.clear();
    UsedMatchElements = {};
    UsesFirstLineRules = false;
    UsesFirstLetterRules = false;
    HasStartingStyleRules = false;
  }

  void RuleFeatureSet::ShrinkToFit() noexcept
  {
    ScopeBreakingHasPseudoClassRules.shrink_to_fit();
    for (auto &[key, rules] : IdRules)
    {
      rules->shrink_to_fit();
    }
    for (auto &[key, rules] : ClassRules)
    {
      rules->shrink_to_fit();
    }
    for (auto &[key, rules] : AttributeRules)
    {
      rules->shrink_to_fit();
    }
    for (auto &[key, rules] : PseudoClassRules)
    {
      rules->shrink_to_fit();
    }
    for (auto &[key, rules] : HasPseudoClassRules)
    {
      rules->shrink_to_fit();
    }
  }
}
