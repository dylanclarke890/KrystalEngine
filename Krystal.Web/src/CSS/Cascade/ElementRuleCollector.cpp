/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Cascade/ElementRuleCollector.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Animations/KeyframeRule.hpp"
#include "Krystal.Web/CSS/Cascade/DeclarationOrigin.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQueryEvaluator.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSStyleSheet.hpp"
#include "Krystal.Web/CSS/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/ScopeRuleSets.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/SelectorMatchingState.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/UserAgentStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Resolution/StyleScope.hpp"
#include "Krystal.Web/CSS/Selectors/Selector.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/DOM/Nodes/ShadowRoot.hpp"
#include "Krystal.Web/DOM/Nodes/StyledElement.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/DOM/Trees/SlotAlgorithms.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSlotElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  struct MatchRequest
  {
    const css::RuleSet &RuleSet;
    ScopeOrdinal StyleScopeOrdinal;
    uint8 RuleSetIndex {0};
    bool MatchingPartPseudoElementRules {false};

    explicit MatchRequest(const css::RuleSet &ruleSet,
                          ScopeOrdinal styleScopeOrdinal = ScopeOrdinal::Element) noexcept
        : RuleSet(ruleSet), StyleScopeOrdinal(styleScopeOrdinal)
    {
    }
  };

  ElementRuleCollector::ElementRuleCollector(const web::Element &element, const ScopeRuleSets &ruleSets,
                                             SelectorMatchingState *selectorMatchingState,
                                             SelectorChecker::Mode mode) noexcept
      : _element(ShareRef(element)), _authorStyle(ShareRef(ruleSets.AuthorStyle())),
        _userStyle(ShareRefPtr(ruleSets.UserStyle())),
        _userAgentMediaQueryStyle(ShareRefPtr(ruleSets.UserAgentMediaQueryStyle())),
        _selectorMatchingState(selectorMatchingState), _mode(mode),
        _result(MatchResult::Create(css::IsLink(element)))
  {
    krys_debug_assert(
      !_selectorMatchingState
      || _selectorMatchingState->SelectorFilter.ParentStackIsConsistent(element.ParentNode()));
  }

  ElementRuleCollector::ElementRuleCollector(const web::Element &element, const RuleSet &authorStyle,
                                             SelectorMatchingState *selectorMatchingState,
                                             SelectorChecker::Mode mode) noexcept
      : _element(ShareRef(element)), _authorStyle(ShareRef(authorStyle)),
        _selectorMatchingState(selectorMatchingState), _mode(mode),
        _result(MatchResult::Create(css::IsLink(element)))
  {
    krys_debug_assert(
      !_selectorMatchingState
      || _selectorMatchingState->SelectorFilter.ParentStackIsConsistent(element.ParentNode()));
  }

  ElementRuleCollector::~ElementRuleCollector() noexcept = default;

  void ElementRuleCollector::SetMedium(const mq::MediaQueryEvaluator &medium) noexcept
  {
    _isPrintStyle = medium.IsPrintMedia();
  }

  const MatchResult &ElementRuleCollector::GetMatchResult() const noexcept
  {
    krys_debug_assert(_mode == SelectorChecker::Mode::ResolvingStyle);
    return *_result;
  }

  Ref<MatchResult> ElementRuleCollector::ReleaseMatchResult() noexcept
  {
    return krys::move(_result);
  }

  const List<RefPtr<const StyleRule>> &ElementRuleCollector::MatchedRuleList() const noexcept
  {
    krys_debug_assert(_mode == SelectorChecker::Mode::CollectingRules);
    return _matchedRuleList;
  }

  inline void ElementRuleCollector::AddMatchedRule(const RuleData &ruleData, uint32 specificity,
                                                   uint32 scopingRootDistance,
                                                   const MatchRequest &matchRequest) noexcept
  {
    auto cascadeLayerPriority = matchRequest.RuleSet.CascadeLayerPriorityFor(ruleData);
    _matchedRules.push_back({&ruleData, specificity, scopingRootDistance, matchRequest.StyleScopeOrdinal,
                             cascadeLayerPriority, matchRequest.RuleSetIndex});
  }

  void ElementRuleCollector::ClearMatchedRules() noexcept
  {
    _matchedRules.clear();
    _matchedRuleTransferIndex = 0;
  }

  inline void ElementRuleCollector::AddElementStyleProperties(const StyleProperties *propertySet,
                                                              CascadeLayerPriority priority,
                                                              IsCacheable isCacheable,
                                                              FromStyleAttribute fromStyleAttribute) noexcept
  {
    if (!propertySet || propertySet->empty())
    {
      return;
    }

    auto matchedProperty = MatchedProperties {ShareRef(*propertySet)};
    matchedProperty.CascadeLayerPriority = priority;
    matchedProperty.FromStyleAttribute = fromStyleAttribute;
    matchedProperty.IsCacheable = isCacheable;
    AddMatchedProperties(krys::move(matchedProperty), DeclarationOrigin::Author);
  }

  bool ElementRuleCollector::IsFirstMatchModeAndHasMatchedAnyRules() const noexcept
  {
    return _mode == SelectorChecker::Mode::StyleInvalidation && !_matchedRules.empty();
  }

  void ElementRuleCollector::CollectMatchingRules(DeclarationOrigin origin) noexcept
  {
    switch (origin)
    {
      case DeclarationOrigin::Author:
      {
        MatchRequest matchRequest(*_authorStyle);
        CollectMatchingRules(matchRequest);
        if (IsFirstMatchModeAndHasMatchedAnyRules())
        {
          return;
        }
        break;
      }

      case DeclarationOrigin::User:
        if (_userStyle)
        {
          MatchRequest matchRequest(*_userStyle);
          CollectMatchingRules(matchRequest);
          if (IsFirstMatchModeAndHasMatchedAnyRules())
          {
            return;
          }
        }
        break;

      case DeclarationOrigin::UserAgent: krys_debug_assert(false); return;
    }

    auto *parent = Element().ParentElement();
    if (parent && dom::TreeTraversal::GetShadowRoot(*parent))
    {
      MatchSlottedPseudoElementRules(origin);
      if (IsFirstMatchModeAndHasMatchedAnyRules())
      {
        return;
      }
    }

    if (dom::TreeTraversal::GetShadowRoot(Element()))
    {
      MatchHostPseudoClassRules(origin);
      if (IsFirstMatchModeAndHasMatchedAnyRules())
      {
        return;
      }
    }

    if (dom::TreeTraversal::ContainingShadowRoot(Element()))
    {
      MatchUserAgentPartRules(origin);
      if (IsFirstMatchModeAndHasMatchedAnyRules())
      {
        return;
      }
      MatchPartPseudoElementRules(origin);
    }
  }

  void ElementRuleCollector::CollectMatchingUserAgentPartRules(const MatchRequest &matchRequest) noexcept
  {
    krys_debug_assert(Element().IsInUserAgentShadowTree());

    auto &rules = matchRequest.RuleSet;
    // FIXME: ::cue rules for WebVTT elements, with media.
    if (auto part = Element().UserAgentPart(); !part.View().empty())
    {
      CollectMatchingRulesForList(rules.UserAgentPartRules(part), matchRequest);
    }
  }

  void ElementRuleCollector::CollectMatchingRules(const MatchRequest &matchRequest) noexcept
  {
    krys_debug_assert_msg(
      !(_mode == SelectorChecker::Mode::StyleInvalidation && _pseudoElementRequest),
      "When in StyleInvalidation or SharingRules, SelectorChecker does not try to match the pseudo ID. While "
      "ElementRuleCollector supports matching a particular pseudoId in this case, this would indicate a "
      "error at "
      "the call site since matching a particular element should be unnecessary.");

    auto &element = Element();
    auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(element);
    if (shadowRoot && shadowRoot->Mode() == dom::ShadowRootMode::UserAgent)
    {
      CollectMatchingUserAgentPartRules(matchRequest);
    }

    bool isHTML = Is<HTMLElement>(element) && Is<HTMLDocument>(element.NodeDocument());

    // We need to collect the rules for id, class, tag, and everything else into a buffer and
    // then sort the buffer.
    auto id = element.IdForStyleResolution();
    if (!id.empty())
    {
      CollectMatchingRulesForList(matchRequest.RuleSet.IdRules(CSSOMStringAtom(id)), matchRequest);
    }
    for (auto &className : element.ClassNames())
    {
      CollectMatchingRulesForList(matchRequest.RuleSet.ClassRules(className), matchRequest);
    }
    if (element.HasAttributes() && matchRequest.RuleSet.HasAttributeRules())
    {
      SmallList<const RuleSet::RuleDataVector *, 4> ruleVectors;
      for (auto &attribute : element.AttributeList())
      {
        if (auto *rules = matchRequest.RuleSet.AttributeRules(attribute->LocalName(), isHTML))
        {
          ruleVectors.push_back(rules);
        }
      }
      for (auto *rules : ruleVectors)
      {
        CollectMatchingRulesForList(rules, matchRequest);
      }
    }
    if (css::IsLink(element))
    {
      CollectMatchingRulesForList(matchRequest.RuleSet.LinkPseudoClassRules(), matchRequest);
    }
    if (css::MatchesFocusPseudoClass(element))
    {
      CollectMatchingRulesForList(matchRequest.RuleSet.FocusPseudoClassRules(), matchRequest);
    }
    if (css::MatchesFocusVisiblePseudoClass(element))
    {
      CollectMatchingRulesForList(matchRequest.RuleSet.FocusVisiblePseudoClassRules(), matchRequest);
    }
    if (&element == element.NodeDocument().DocumentElement().get())
    {
      CollectMatchingRulesForList(matchRequest.RuleSet.RootElementRules(), matchRequest);
    }
    CollectMatchingRulesForList(matchRequest.RuleSet.TagRules(element.LocalName(), isHTML), matchRequest);
    CollectMatchingRulesForList(matchRequest.RuleSet.UniversalRules(), matchRequest);
  }

  List<MatchedProperties> &ElementRuleCollector::DeclarationsForOrigin(DeclarationOrigin origin) noexcept
  {
    switch (origin)
    {
      case DeclarationOrigin::UserAgent: return _result->UserAgentDeclarations;
      case DeclarationOrigin::User:      return _result->UserDeclarations;
      case DeclarationOrigin::Author:    return _result->AuthorDeclarations;
    }
    krys_debug_assert(false);
    return _result->AuthorDeclarations;
  }

  void ElementRuleCollector::SortAndTransferMatchedRules(DeclarationOrigin origin) noexcept
  {
    if (_matchedRules.empty())
    {
      return;
    }

    SortMatchedRules();

    TransferMatchedRules(origin);
  }

  void ElementRuleCollector::TransferMatchedRules(DeclarationOrigin origin,
                                                  Maybe<ScopeOrdinal> fromScope) noexcept
  {
    if (_mode != SelectorChecker::Mode::CollectingRules)
    {
      DeclarationsForOrigin(origin).reserve(_matchedRules.size());
    }

    for (; _matchedRuleTransferIndex < _matchedRules.size(); ++_matchedRuleTransferIndex)
    {
      auto &matchedRule = _matchedRules[_matchedRuleTransferIndex];
      if (fromScope && matchedRule.StyleScopeOrdinal < *fromScope)
      {
        break;
      }

      if (_mode == SelectorChecker::Mode::CollectingRules)
      {
        _matchedRuleList.push_back(ShareRefPtr(&matchedRule.RuleData->StyleRule()));
        continue;
      }

      AddMatchedProperties(
        {
          ShareRef(matchedRule.RuleData->StyleRule().Properties()),
          matchedRule.RuleData->GetPropertyAllowlist(),
          matchedRule.StyleScopeOrdinal,
          FromStyleAttribute::No,
          matchedRule.CascadeLayerPriority,
          matchedRule.RuleData->UsedRuleTypes(),
        },
        origin);
    }
  }

  void ElementRuleCollector::MatchAuthorRules() noexcept
  {
    ClearMatchedRules();

    CollectMatchingRules(DeclarationOrigin::Author);

    SortAndTransferMatchedRules(DeclarationOrigin::Author);
  }

  bool ElementRuleCollector::MatchesAnyAuthorRules() noexcept
  {
    ClearMatchedRules();

    CollectMatchingRules(DeclarationOrigin::Author);

    return !_matchedRules.empty();
  }

  void ElementRuleCollector::MatchUserAgentPartRules(DeclarationOrigin origin) noexcept
  {
    krys_debug_assert(Element().IsInShadowTree());
    auto *shadowRoot = dom::TreeTraversal::ContainingShadowRoot(Element());
    if (!shadowRoot || shadowRoot->Mode() != dom::ShadowRootMode::UserAgent)
    {
      return;
    }

    // Look up user agent parts also from the host scope style as they are web-exposed.
    auto *hostRules =
      StyleScope::ForNode(*shadowRoot->Host()).GetResolver().RuleSets().StyleForDeclarationOrigin(origin);
    if (!hostRules)
    {
      return;
    }

    MatchRequest hostRequest {*hostRules, ScopeOrdinal::ContainingHost};
    CollectMatchingUserAgentPartRules(hostRequest);
  }

  void ElementRuleCollector::MatchHostPseudoClassRules(DeclarationOrigin origin) noexcept
  {
    auto *shadowRoot = dom::TreeTraversal::GetShadowRoot(Element());
    krys_debug_assert(shadowRoot);

    auto *shadowRules = shadowRoot->StyleScope().GetResolver().RuleSets().StyleForDeclarationOrigin(origin);
    if (!shadowRules)
    {
      return;
    }

    auto collect = [&](const RuleSet::RuleDataVector &rules)
    {
      if (rules.empty())
      {
        return;
      }

      MatchRequest hostMatchRequest {*shadowRules, ScopeOrdinal::Shadow};
      CollectMatchingRulesForList(&rules, hostMatchRequest);
    };

    if (shadowRules->HasHostOrScopePseudoClassRulesInUniversalBucket())
    {
      if (auto *universalRules = shadowRules->UniversalRules())
      {
        collect(*universalRules);
      }
    }

    collect(shadowRules->HostPseudoClassRules());
  }

  void ElementRuleCollector::MatchSlottedPseudoElementRules(DeclarationOrigin origin) noexcept
  {
    auto *slot = dom::SlotAlgorithms::GetAssignedSlot(Element());
    auto styleScopeOrdinal = ScopeOrdinal::FirstSlot;

    for (; slot; slot = dom::SlotAlgorithms::GetAssignedSlot(*slot), ++styleScopeOrdinal)
    {
      auto &styleScope = StyleScope::ForNode(*slot);
      if (!styleScope.GetResolver().RuleSets().IsAuthorStyleDefined())
      {
        continue;
      }

      auto *scopeRules = styleScope.GetResolver().RuleSets().StyleForDeclarationOrigin(origin);
      if (!scopeRules)
      {
        continue;
      }

      MatchRequest scopeMatchRequest(*scopeRules, styleScopeOrdinal);
      CollectMatchingRulesForList(&scopeRules->SlottedPseudoElementRules(), scopeMatchRequest);

      if (styleScopeOrdinal == ScopeOrdinal::SlotLimit)
      {
        break;
      }
    }
  }

  void ElementRuleCollector::MatchPartPseudoElementRules(DeclarationOrigin origin) noexcept
  {
    if (!dom::TreeTraversal::ContainingShadowRoot(Element()))
    {
      return;
    }

    bool isUserAgentPart =
      dom::TreeTraversal::ContainingShadowRoot(Element())->Mode() == dom::ShadowRootMode::UserAgent
      && Element().UserAgentPart() != null;

    auto &partMatchingElement = isUserAgentPart ? *dom::TreeTraversal::ShadowHost(Element()) : Element();
    // An element without a part attribute has no part names.
    if (!partMatchingElement.HasAttribute(u8"part")
        || !dom::TreeTraversal::ContainingShadowRoot(partMatchingElement))
    {
      return;
    }

    MatchPartPseudoElementRulesForScope(partMatchingElement, origin);
  }

  void ElementRuleCollector::MatchPartPseudoElementRulesForScope(const web::Element &partMatchingElement,
                                                                 DeclarationOrigin origin) noexcept
  {
    auto *element = &partMatchingElement;
    auto styleScopeOrdinal = ScopeOrdinal::Element;

    for (; element; element = dom::TreeTraversal::ShadowHost(*element), --styleScopeOrdinal)
    {
      auto &styleScope = StyleScope::ForNode(const_cast<web::Element &>(*element));
      if (!styleScope.GetResolver().RuleSets().IsAuthorStyleDefined())
      {
        continue;
      }

      auto *hostRules = styleScope.GetResolver().RuleSets().StyleForDeclarationOrigin(origin);
      if (!hostRules)
      {
        continue;
      }

      MatchRequest scopeMatchRequest(*hostRules, styleScopeOrdinal);
      scopeMatchRequest.MatchingPartPseudoElementRules = true;

      CollectMatchingRulesForList(&hostRules->PartPseudoElementRules(), scopeMatchRequest);

      // Element may only be exposed to styling from enclosing scopes via exportparts attributes.
      if (element != &partMatchingElement
          && dom::TreeTraversal::GetShadowRoot(*element)->GetPartMappings().empty())
      {
        break;
      }

      if (styleScopeOrdinal == ScopeOrdinal::ContainingHostLimit)
      {
        break;
      }
    }
  }

  void ElementRuleCollector::MatchUserRules() noexcept
  {
    ClearMatchedRules();

    CollectMatchingRules(DeclarationOrigin::User);

    SortAndTransferMatchedRules(DeclarationOrigin::User);
  }

  void ElementRuleCollector::MatchUARules() noexcept
  {
    // The user agent's rule sets are one origin, sorted together: the default sheets, the quirks sheet in
    // quirks mode, then the default sheets' rules under media queries the document evaluates.
    ClearMatchedRules();
    auto *userAgentStyleSheet =
      _isPrintStyle ? UserAgentStyle::DefaultPrintStyle : UserAgentStyle::DefaultStyle;
    CollectMatchingUARules(*userAgentStyleSheet, 0);
    if (Element().NodeDocument().InQuirksMode())
    {
      CollectMatchingUARules(*UserAgentStyle::DefaultQuirksStyle, 1);
    }
    if (_userAgentMediaQueryStyle)
    {
      CollectMatchingUARules(*_userAgentMediaQueryStyle, 2);
    }
    SortAndTransferMatchedRules(DeclarationOrigin::UserAgent);
  }

  void ElementRuleCollector::CollectMatchingUARules(const RuleSet &rules, uint8 ruleSetIndex) noexcept
  {
    MatchRequest matchRequest(rules);
    matchRequest.RuleSetIndex = ruleSetIndex;
    CollectMatchingRules(matchRequest);
  }

  inline bool ElementRuleCollector::RuleMatches(const RuleData &ruleData, uint32 &specificity,
                                                ScopeOrdinal styleScopeOrdinal,
                                                const Maybe<ScopingRootWithDistance> &scopingRoot) noexcept
  {
    // We know a sufficiently simple single part selector matches simply because we found it from the rule
    // hash when filtering the RuleSet. This is limited to HTML only so we don't need to check the namespace
    // (because of tag name match).
    auto matchBasedOnRuleHash = ruleData.GetMatchBasedOnRuleHash();
    if (matchBasedOnRuleHash != MatchBasedOnRuleHash::None && Is<HTMLElement>(Element()))
    {
      krys_debug_assert_msg(
        !_pseudoElementRequest,
        "If we match based on the rule hash while collecting for a particular pseudo element "
        "ID, we would add incorrect rules for that pseudo element ID. We should never end in "
        "RuleMatches() with a pseudo element if the ruleData cannot match any pseudo element.");

      switch (matchBasedOnRuleHash)
      {
        case MatchBasedOnRuleHash::None:      krys_debug_assert(false); break;
        case MatchBasedOnRuleHash::Universal: specificity = 0; break;
        case MatchBasedOnRuleHash::ClassA:
          specificity = ToUnderlying(SelectorSpecificityIncrement::ClassA);
          break;
        case MatchBasedOnRuleHash::ClassB:
          specificity = ToUnderlying(SelectorSpecificityIncrement::ClassB);
          break;
        case MatchBasedOnRuleHash::ClassC:
          specificity = ToUnderlying(SelectorSpecificityIncrement::ClassC);
          break;
      }
      return true;
    }

    SelectorChecker::CheckingContext context(_mode);
    if (_pseudoElementRequest)
    {
      auto &pseudoElementIdentifier = _pseudoElementRequest->Identifier();
      context.SetRequestedPseudoElement(pseudoElementIdentifier);
    }
    context.StyleScopeOrdinal = styleScopeOrdinal;
    context.SelectorMatchingState = _selectorMatchingState;
    if (scopingRoot)
    {
      context.Scope = scopingRoot->ScopingRoot;
    }

    auto *selector = ruleData.Selector();
    // Slow path.
    SelectorChecker selectorChecker(Element().NodeDocument());
    bool selectorMatches = selectorChecker.Match(*selector, Element(), context);
    if (selectorMatches)
    {
      specificity = selector->ComputeSpecificity();
    }

    _matchedPseudoElements.Add(context.PublicPseudoElements);
    _styleRelations.append_range(context.StyleRelations);

    return selectorMatches;
  }

  void ElementRuleCollector::CollectMatchingRulesForList(const RuleSet::RuleDataVector *rules,
                                                         const MatchRequest &matchRequest) noexcept
  {
    if (!rules)
    {
      return;
    }

    for (auto &ruleData : *rules)
    {
      if (!ruleData.IsEnabled()) KRYS_UNLIKELY
      {
        continue;
      }

      if (!ruleData.CanMatchPseudoElement() && _pseudoElementRequest)
      {
        continue;
      }

      if (_selectorMatchingState
          && _selectorMatchingState->SelectorFilter.FastRejectSelector(
            ruleData.DescendantSelectorIdentifierHashes()))
      {
        continue;
      }

      // A rule with no declarations has nothing to apply, unless the caller asks for every rule.
      if (ruleData.StyleRule().Properties().empty() && !_shouldIncludeEmptyRules)
      {
        continue;
      }

      if (matchRequest.RuleSet.HasContainerQueries() && !ContainerQueriesMatch(ruleData, matchRequest))
      {
        continue;
      }

      Maybe<ScopingRoots> scopingRoots;
      if (matchRequest.RuleSet.HasScopeRules())
      {
        auto [result, roots] = ScopeRulesMatch(ruleData, matchRequest);
        if (!result)
        {
          continue;
        }
        scopingRoots = krys::move(roots);
      }

      auto addRuleIfMatches = [&](const ScopingRootWithDistance &scopingRootWithDistance = {})
      {
        uint32 specificity {0};
        if (RuleMatches(ruleData, specificity, matchRequest.StyleScopeOrdinal, scopingRootWithDistance))
        {
          AddMatchedRule(ruleData, specificity, scopingRootWithDistance.Distance, matchRequest);
        }
      };

      if (scopingRoots)
      {
        for (auto &scopingRoot : *scopingRoots)
        {
          addRuleIfMatches(scopingRoot);
        }
        continue;
      }

      addRuleIfMatches();
      if (IsFirstMatchModeAndHasMatchedAnyRules())
      {
        return;
      }
    }
  }

  bool ElementRuleCollector::ContainerQueriesMatch(const RuleData &ruleData,
                                                   const MatchRequest &matchRequest) const noexcept
  {
    auto queries = matchRequest.RuleSet.ContainerQueriesFor(ruleData);

    if (queries.empty())
    {
      return true;
    }

    // Style bits indicating which pseudo-elements match are set during regular element matching. Container
    // queries need to be evaluate in the right mode.
    auto selectionMode = [&]
    {
      if (matchRequest.MatchingPartPseudoElementRules)
      {
        return ContainerQueryEvaluator::SelectionMode::PartPseudoElement;
      }
      if (ruleData.CanMatchPseudoElement()
          && !css::ComplexSelectorMatchesElementBackedPseudoElement(*ruleData.Selector()))
      {
        return ContainerQueryEvaluator::SelectionMode::PseudoElement;
      }
      return ContainerQueryEvaluator::SelectionMode::Element;
    }();

    auto *containerQueryEvaluationState =
      _selectorMatchingState ? &_selectorMatchingState->ContainerQueryEvaluationState : nullptr;

    // "Style rules defined on an element inside multiple nested container queries apply when all of the
    // wrapping container queries are true for that element."
    ContainerQueryEvaluator evaluator(Element(), selectionMode, matchRequest.StyleScopeOrdinal,
                                      containerQueryEvaluationState);
    // "A container query list is true if any of its component <container-condition>s are true."
    for (const auto *list : queries)
    {
      if (std::ranges::none_of(*list, [&](const auto &query) { return evaluator.Evaluate(query); }))
      {
        return false;
      }
    }
    return true;
  }

  std::pair<bool, Maybe<ElementRuleCollector::ScopingRoots>>
    ElementRuleCollector::ScopeRulesMatch(const RuleData &ruleData,
                                          const MatchRequest &matchRequest) const noexcept
  {
    auto scopeRules = matchRequest.RuleSet.ScopeRulesFor(ruleData);

    if (scopeRules.empty())
    {
      return {true, {}};
    }

    SelectorChecker checker(Element().NodeDocument());
    SelectorChecker::CheckingContext context(_mode);
    context.StyleScopeOrdinal = matchRequest.StyleScopeOrdinal;

    ScopingRoots scopingRoots;
    auto isWithinScope = [&](const ScopeRule &rule)
    {
      auto previousScopingRoots = krys::move(scopingRoots);
      // The last rule (=innermost @scope rule) determines the scoping roots
      scopingRoots.clear();

      auto findScopingRoots = [&](const SelectorList &selectorList)
      {
        uint32 distance = 0;
        const web::Element *ancestor = &Element();
        bool shadowHostCrossed = false;
        while (ancestor && !shadowHostCrossed)
        {
          auto subContext = context;
          if (dom::TreeTraversal::GetShadowRoot(*ancestor))
          {
            subContext.StyleScopeOrdinal = ScopeOrdinal::Shadow;
            shadowHostCrossed = true;
          }
          // An ancestor is a scoping root once, however many of the selectors (or outer roots) it matches.
          auto matchesWithin =
            [&](const Selector &selector, const ScopingRootWithDistance *previousScopingRoot)
          {
            if (previousScopingRoot)
            {
              subContext.Scope = previousScopingRoot->ScopingRoot;
            }
            return checker.Match(selector, *ancestor, subContext);
          };
          auto matches = [&](const Selector &selector)
          {
            if (previousScopingRoots.empty())
            {
              return matchesWithin(selector, nullptr);
            }
            return std::ranges::any_of(previousScopingRoots, [&](const ScopingRootWithDistance &previous)
                                       { return matchesWithin(selector, &previous); });
          };
          for (auto &selector : selectorList)
          {
            if (matches(selector))
            {
              scopingRoots.push_back({ShareRefPtr(ancestor), distance});
              break;
            }
          }

          ++distance;
          ancestor = dom::TreeTraversal::ParentOrShadowHostElement(*ancestor);
        }
      };

      // An element is in scope if:
      //     It is an inclusive descendant of the scoping root, and
      //     It is not an inclusive descendant of a scoping limit.
      auto isWithinScopingRootsAndScopeEnd = [&](const SelectorList &scopeEnd)
      {
        auto match = [&](const ContainerNode *scopingRoot, const Selector &selector)
        {
          auto subContext = context;
          subContext.Scope = ShareRefPtr(scopingRoot);
          const web::Element *ancestor = &Element();
          while (ancestor)
          {
            if (checker.Match(selector, *ancestor, subContext))
            {
              return true;
            }
            if (ancestor == scopingRoot)
            {
              // The end of the scope can't be an ancestor of the start of the scope.
              return false;
            }
            ancestor = dom::TreeTraversal::ParentOrShadowHostElement(*ancestor);
          }
          return false;
        };

        ScopingRoots scopingRootsWithinScope;
        for (auto &scopingRootWithDistance : scopingRoots)
        {
          bool anyScopingLimitMatch = false;
          for (auto &selector : scopeEnd)
          {
            if (match(scopingRootWithDistance.ScopingRoot.get(), selector))
            {
              anyScopingLimitMatch = true;
              break;
            }
          }
          if (!anyScopingLimitMatch)
          {
            scopingRootsWithinScope.push_back(scopingRootWithDistance);
          }
        }
        return scopingRootsWithinScope;
      };

      auto &scopeStart = rule.ScopeStart();
      if (!scopeStart.IsEmpty())
      {
        findScopingRoots(scopeStart);
        if (scopingRoots.empty())
        {
          return false;
        }
      }
      else
      {
        // The scoping root is the parent element of the owner node of the stylesheet where the @scope rule is
        // defined. (If no such element exists, then the scoping root is the root of the containing node tree.
        auto styleSheetContents = rule.GetStyleSheetContents();
        if (!styleSheetContents)
        {
          return false;
        }

        auto *rootStyleSheet = styleSheetContents->RootStyleSheet();
        krys_debug_assert(rootStyleSheet);
        if (!rootStyleSheet)
        {
          return false;
        }

        // "If no <scope-start> is specified, the scoping root is the parent element of the owner node of the
        // stylesheet where the @scope rule is defined. (If no such element exists and the containing node
        // tree is a shadow tree, then the scoping root is the shadow host. Otherwise, the scoping root is the
        // root of the containing node tree.)"
        // @see https://drafts.csswg.org/css-cascade-6/#scope-limits
        auto appendImplicitScopingRoot = [&](const CSSStyleSheet &client)
        {
          // Only a root the element is an inclusive descendant of scopes it. The proximity is the number of
          // elements up to the root, crossing into the shadow host; a document root is one past the document
          // element.
          auto addScopingRootWithDistance = [&](const ContainerNode &scopingRoot)
          {
            uint32 distance = 0;
            for (const web::Element *ancestor = &Element(); ancestor;
                 ancestor = dom::TreeTraversal::ParentOrShadowHostElement(*ancestor), ++distance)
            {
              if (ancestor == &scopingRoot)
              {
                scopingRoots.push_back({ShareRefPtr(&scopingRoot), distance});
                return;
              }
              if (!Is<web::Element>(scopingRoot) && ancestor->ParentNode() == &scopingRoot)
              {
                scopingRoots.push_back({ShareRefPtr(&scopingRoot), distance + 1});
                return;
              }
            }
          };

          // The scoping root for a sheet with no parent element in the tree it's in.
          auto addTreeRoot = [&](const ContainerNode &treeRoot)
          {
            if (auto *shadowRoot = DynamicDowncast<ShadowRoot>(treeRoot))
            {
              if (auto *shadowHost = shadowRoot->Host())
              {
                addScopingRootWithDistance(*shadowHost);
              }
              return;
            }
            addScopingRootWithDistance(treeRoot);
          };

          if (auto *owner = client.OwnerNode())
          {
            if (auto *parentElement = owner->ParentElement())
            {
              addScopingRootWithDistance(*parentElement);
            }
            else if (auto *parent = owner->ParentNode())
            {
              addTreeRoot(*parent);
            }
            return;
          }

          // A constructed style sheet has no owner node: each tree adopting it is one it's in.
          for (auto &adoptingTreeScope : client.AdoptingTreeScopes())
          {
            auto *treeRoot = adoptingTreeScope.get();
            if (treeRoot && &treeRoot->NodeDocument() == &Element().NodeDocument())
            {
              addTreeRoot(*treeRoot);
            }
          }
        };

        // Each client might act as a scoping root.
        for (auto *client : rootStyleSheet->Clients())
        {
          appendImplicitScopingRoot(*client);
        }
        if (scopingRoots.empty())
        {
          return false;
        }
      }

      auto &scopeEnd = rule.ScopeEnd();
      if (!scopeEnd.IsEmpty())
      {
        auto scopingRootsWithinScope = isWithinScopingRootsAndScopeEnd(scopeEnd);
        if (scopingRootsWithinScope.empty())
        {
          return false;
        }
        scopingRoots = krys::move(scopingRootsWithinScope);
      }
      // element is in the @scope donut
      return true;
    };

    // We need to respect each nested @scope to collect this rule
    for (auto &rule : scopeRules)
    {
      if (!isWithinScope(*rule))
      {
        return {false, {}};
      }
    }

    return {true, krys::move(scopingRoots)};
  }

  namespace
  {
    KRYS_NODISCARD bool CompareRules(const MatchedRule &r1, const MatchedRule &r2) noexcept
    {
      // For normal properties the earlier scope wins. This may be reversed by !important which is handled
      // when resolving cascade.
      if (r1.StyleScopeOrdinal != r2.StyleScopeOrdinal)
      {
        return r1.StyleScopeOrdinal > r2.StyleScopeOrdinal;
      }

      if (r1.CascadeLayerPriority != r2.CascadeLayerPriority)
      {
        return r1.CascadeLayerPriority < r2.CascadeLayerPriority;
      }

      if (r1.Specificity != r2.Specificity)
      {
        return r1.Specificity < r2.Specificity;
      }

      // Rule with the smallest distance has priority.
      if (r1.ScopingRootDistance != r2.ScopingRootDistance)
      {
        return r2.ScopingRootDistance < r1.ScopingRootDistance;
      }

      if (r1.RuleSetIndex != r2.RuleSetIndex)
      {
        return r1.RuleSetIndex < r2.RuleSetIndex;
      }
      return r1.RuleData->Position() < r2.RuleData->Position();
    }
  }

  void ElementRuleCollector::SortMatchedRules() noexcept
  {
    std::ranges::sort(_matchedRules, CompareRules);
  }

  void ElementRuleCollector::MatchAllRules(bool matchAuthorAndUserStyles, bool includeSMILProperties) noexcept
  {
    MatchUARules();

    // Now we check user sheet rules.
    if (matchAuthorAndUserStyles)
    {
      MatchUserRules();
    }

    if (auto *styledElement = DynamicDowncast<StyledElement>(Element()))
    {
      if (auto *presentationalHintStyle = styledElement->PresentationalHintStyle())
      {
        // @see https://html.spec.whatwg.org/multipage/rendering.html#presentational-hints

        // Presentation attributes in SVG elements tend to be unique and not restyled often. Avoid bloating
        // the cache.
        // FIXME: Refcount is an imperfect proxy for sharing within a single document.
        constexpr static auto matchedDeclarationsCacheSharingThreshold = 4;
        bool allowFullCaching =
          !Is<SVGElement>(*styledElement)
          || presentationalHintStyle->GetRefCount() > matchedDeclarationsCacheSharingThreshold;

        auto isCacheable = allowFullCaching ? IsCacheable::Yes : IsCacheable::Partially;
        AddElementStyleProperties(presentationalHintStyle,
                                  RuleSet::CascadeLayerPriorityForPresentationalHints, isCacheable);
      }

      // Tables and table cells share an additional presentation style that must be applied
      // after all attributes, since their style depends on the values of multiple attributes.
      AddElementStyleProperties(styledElement->AdditionalPresentationalHintStyle(),
                                RuleSet::CascadeLayerPriorityForPresentationalHints);
    }

    if (matchAuthorAndUserStyles)
    {
      ClearMatchedRules();

      CollectMatchingRules(DeclarationOrigin::Author);
      SortMatchedRules();

      TransferMatchedRules(DeclarationOrigin::Author, ScopeOrdinal::Element);

      // Inline style behaves as if it has higher specificity than any rule.
      AddElementInlineStyleProperties(includeSMILProperties);

      // Rules from the host scopes override inline style.
      TransferMatchedRules(DeclarationOrigin::Author);
    }
  }

  void ElementRuleCollector::AddElementInlineStyleProperties(bool includeSMILProperties) noexcept
  {
    auto *styledElement = DynamicDowncast<StyledElement>(Element());
    if (!styledElement)
    {
      return;
    }

    if (auto *inlineStyle = styledElement->InlineStyle())
    {
      auto isInlineStyleCacheable = inlineStyle->IsMutable() ? IsCacheable::No : IsCacheable::Yes;
      AddElementStyleProperties(inlineStyle, RuleSet::CascadeLayerPriorityForUnlayered,
                                isInlineStyleCacheable, FromStyleAttribute::Yes);
    }

    if (includeSMILProperties)
    {
      if (auto *svgElement = DynamicDowncast<SVGElement>(Element()))
      {
        AddElementStyleProperties(svgElement->AnimatedSMILStyleProperties(),
                                  RuleSet::CascadeLayerPriorityForUnlayered, IsCacheable::No);
      }
    }
  }

  void ElementRuleCollector::AddMatchedProperties(MatchedProperties &&matchedProperties,
                                                  DeclarationOrigin origin) noexcept
  {
    auto &declarations = DeclarationsForOrigin(origin);
    if (!declarations.empty() && declarations.back() == matchedProperties)
    {
      // It might also be beneficial to overwrite the previous declaration (insteading of appending) if it
      // affects the same exact properties.
      return;
    }
    if (matchedProperties.UsedRuleTypes.contains(UsedRuleType::StartingStyle))
    {
      _result->UsedRuleTypes.Add(UsedRuleType::StartingStyle);
    }

    if (matchedProperties.IsCacheable == IsCacheable::Partially && !_result->IsCompletelyNonCacheable)
    {
      for (const auto &property : *matchedProperties.Properties)
      {
        _result->NonCacheablePropertyIds.push_back(property.Id());
      }
    }
    if (matchedProperties.IsCacheable == IsCacheable::No)
    {
      _result->IsCompletelyNonCacheable = true;
      _result->NonCacheablePropertyIds.clear();
    }

    declarations.push_back(krys::move(matchedProperties));
  }

  void ElementRuleCollector::AddAuthorKeyframeRules(const KeyframeRule &keyframe) noexcept
  {
    krys_debug_assert(_result->AuthorDeclarations.empty());
    auto propertyAllowlist = _pseudoElementRequest
                               ? PropertyAllowlistForPseudoElement(_pseudoElementRequest->GetType())
                               : PropertyAllowlist::None;
    _result->AuthorDeclarations.push_back({ShareRef(keyframe.Properties()), propertyAllowlist});
  }
}
