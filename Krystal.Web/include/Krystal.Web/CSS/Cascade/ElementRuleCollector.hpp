/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2003, 2004, 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2013, 2014 Apple Inc. All rights
 * reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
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
#include "Krystal.Web/CSS/Shadow/ScopeOrdinal.hpp"
#include <limits>
#include <utility>

namespace krys::web::css
{
  class KeyframeRule;
  class SelectorList;
  class StyleRule;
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
  class ScopeRuleSets;
  struct SelectorMatchingState;

  struct MatchedRule
  {
    const css::RuleEntry *Entry {nullptr};
    uint32 Specificity {0};
    uint32 ScopingRootDistance {0};
    ScopeOrdinal StyleScopeOrdinal;
    css::CascadeLayerPriority CascadeLayerPriority;
    /// @brief Which of an origin's rule sets the rule is from, in order of appearance (the user agent has
    /// several); positions only order rules of the same set.
    uint8 RuleSetIndex {0};
  };

  /// @brief Collects the rules that match an element (or one of its pseudo-elements) from the rule sets that
  /// can style it, and turns them into declaration blocks per origin, in cascade order.
  class ElementRuleCollector
  {
    KRYS_NON_COPYABLE(ElementRuleCollector);

    struct ScopingRootWithDistance
    {
      RefPtr<const ContainerNode> ScopingRoot;
      uint32 Distance {std::numeric_limits<uint32>::max()};
    };

    using ScopingRoots = SmallList<ScopingRootWithDistance, 2>;

  private:
    const Ref<const web::Element> _element;
    Ref<const RuleSet> _authorStyle;
    RefPtr<const RuleSet> _userStyle;
    RefPtr<const RuleSet> _userAgentMediaQueryStyle;
    SelectorMatchingState *_selectorMatchingState;

    bool _shouldIncludeEmptyRules {false};
    bool _isPrintStyle {false};
    Maybe<PseudoElementRequest> _pseudoElementRequest;
    const SelectorChecker::Mode _mode {SelectorChecker::Mode::ResolvingStyle};

    SmallList<MatchedRule, 64> _matchedRules;
    size_t _matchedRuleTransferIndex {0};

    // Output.
    List<RefPtr<const StyleRule>> _matchedRuleList;
    Ref<MatchResult> _result;
    StyleRelationList _styleRelations;
    EnumSet<css::PseudoElementType> _matchedPseudoElements;

  public:
    ElementRuleCollector(const web::Element &element, const ScopeRuleSets &ruleSets,
                         SelectorMatchingState *selectorMatchingState,
                         SelectorChecker::Mode mode = SelectorChecker::Mode::ResolvingStyle) noexcept;

    ElementRuleCollector(const web::Element &element, const RuleSet &authorStyle,
                         SelectorMatchingState *selectorMatchingState,
                         SelectorChecker::Mode mode = SelectorChecker::Mode::ResolvingStyle) noexcept;

    ~ElementRuleCollector() noexcept;

    void SetIncludeEmptyRules(bool value) noexcept
    {
      _shouldIncludeEmptyRules = value;
    }

    void MatchAllRules(bool matchAuthorAndUserStyles, bool includeSMILProperties) noexcept;

    void MatchUARules() noexcept;

    void MatchAuthorRules() noexcept;

    void MatchUserRules() noexcept;

    KRYS_NODISCARD bool MatchesAnyAuthorRules() noexcept;

    void SetPseudoElementRequest(const Maybe<PseudoElementRequest> &request) noexcept
    {
      _pseudoElementRequest = request;
    }

    void SetMedium(const mq::MediaQueryEvaluator &medium) noexcept;

    KRYS_NODISCARD const MatchResult &GetMatchResult() const noexcept;

    KRYS_NODISCARD Ref<MatchResult> ReleaseMatchResult() noexcept;

    KRYS_NODISCARD const List<RefPtr<const StyleRule>> &MatchedRuleList() const noexcept;

    void ClearMatchedRules() noexcept;

    KRYS_NODISCARD EnumSet<css::PseudoElementType> MatchedPseudoElements() const noexcept
    {
      return _matchedPseudoElements;
    }

    KRYS_NODISCARD const StyleRelationList &StyleRelations() const noexcept
    {
      return _styleRelations;
    }

    void AddAuthorKeyframeRules(const KeyframeRule &keyframe) noexcept;

  private:
    void AddElementStyleProperties(const StyleProperties *propertySet, CascadeLayerPriority priority,
                                   IsCacheable isCacheable = IsCacheable::Yes,
                                   FromStyleAttribute fromStyleAttribute = FromStyleAttribute::No) noexcept;

    void CollectMatchingUARules(const RuleSet &rules, uint8 ruleSetIndex) noexcept;

    void AddElementInlineStyleProperties(bool includeSMILProperties) noexcept;

    void MatchUserAgentPartRules(DeclarationOrigin origin) noexcept;

    void MatchHostPseudoClassRules(DeclarationOrigin origin) noexcept;

    void MatchSlottedPseudoElementRules(DeclarationOrigin origin) noexcept;

    void MatchPartPseudoElementRules(DeclarationOrigin origin) noexcept;

    void MatchPartPseudoElementRulesForScope(const web::Element &partMatchingElement,
                                             DeclarationOrigin origin) noexcept;

    void CollectMatchingRules(DeclarationOrigin origin) noexcept;

    void CollectMatchingRules(const MatchRequest &matchRequest) noexcept;

    void CollectMatchingUserAgentPartRules(const MatchRequest &matchRequest) noexcept;

    void CollectMatchingRulesForList(const RuleSet::RuleEntryList *rules,
                                     const MatchRequest &matchRequest) noexcept;

    KRYS_NODISCARD bool IsFirstMatchModeAndHasMatchedAnyRules() const noexcept;

    KRYS_NODISCARD bool RuleMatches(const RuleEntry &ruleEntry, uint32 &specificity,
                                    ScopeOrdinal styleScopeOrdinal,
                                    const Maybe<ScopingRootWithDistance> &scopingRoot = {}) noexcept;

    KRYS_NODISCARD bool ContainerQueriesMatch(const RuleEntry &ruleEntry,
                                              const MatchRequest &matchRequest) const noexcept;

    KRYS_NODISCARD std::pair<bool, Maybe<ScopingRoots>>
      ScopeRulesMatch(const RuleEntry &ruleEntry, const MatchRequest &matchRequest) const noexcept;

    void SortMatchedRules() noexcept;

    KRYS_NODISCARD List<MatchedProperties> &DeclarationsForOrigin(DeclarationOrigin origin) noexcept;

    void SortAndTransferMatchedRules(DeclarationOrigin origin) noexcept;

    void TransferMatchedRules(DeclarationOrigin origin, Maybe<ScopeOrdinal> fromScope = {}) noexcept;

    void AddMatchedRule(const RuleEntry &ruleEntry, uint32 specificity, uint32 scopingRootDistance,
                        const MatchRequest &matchRequest) noexcept;

    void AddMatchedProperties(MatchedProperties &&matchedProperties, DeclarationOrigin origin) noexcept;

    KRYS_NODISCARD const web::Element &Element() const noexcept
    {
      return *_element;
    }
  };
}
