/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQuery.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQuery.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleData.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleFeature.hpp"
#include <algorithm>
#include <limits>

namespace krys::web::css::mq
{
  class MediaQueryEvaluator;
}

namespace krys::web::css
{
  class RuleSet;

  using CascadeLayerPriority = uint16;

  struct RuleSetAndNegation
  {
    RefPtr<const css::RuleSet> RuleSet;
    css::IsNegation IsNegation {css::IsNegation::No};
  };

  using InvalidationRuleSetVector = SmallList<RuleSetAndNegation, 1>;

  struct DynamicMediaQueryEvaluationChanges
  {
    enum class Type : uint8
    {
      InvalidateStyle,
      ResetStyle,
    };

    Type ChangeType;
    InvalidationRuleSetVector InvalidationRuleSets;

    void Append(DynamicMediaQueryEvaluationChanges other) noexcept
    {
      ChangeType = std::max(ChangeType, other.ChangeType);
      if (ChangeType == Type::ResetStyle)
      {
        InvalidationRuleSets.clear();
      }
      else
      {
        for (auto &ruleSet : other.InvalidationRuleSets)
        {
          InvalidationRuleSets.push_back(krys::move(ruleSet));
        }
      }
    }
  };

  /// @brief The style rules of a set of style sheets, bucketed by the rightmost compound selector of each
  /// complex selector so matching only looks at rules that can match an element.
  class RuleSet : public RefCounted<RuleSet>
  {
    friend class RuleSetBuilder;
    KRYS_NON_COPYABLE(RuleSet);

  public:
    using RuleDataVector = SmallList<RuleData, 1>;
    using AtomRuleMap = HashMap<CSSOMStringAtom, UniquePtr<RuleDataVector>>;

    constexpr static auto CascadeLayerPriorityForPresentationalHints =
      std::numeric_limits<CascadeLayerPriority>::min();
    constexpr static auto CascadeLayerPriorityForUnlayered = std::numeric_limits<CascadeLayerPriority>::max();

  private:
    using CascadeLayerIdentifier = uint32;
    using ContainerQueryIdentifier = uint32;
    using ScopeRuleIdentifier = uint32;

    struct ResolverMutatingRule
    {
      Ref<css::Rule> Rule;
      CascadeLayerIdentifier LayerIdentifier;
    };

    struct CollectedMediaQueryChanges
    {
      bool RequiredFullReset {false};
      List<size_t> ChangedQueryIndexes;
      List<List<Ref<const StyleRule>> *> AffectedRules;
    };

    struct CascadeLayer
    {
      CascadeLayerName ResolvedName;
      CascadeLayerIdentifier ParentIdentifier;
      CascadeLayerPriority Priority {0};
    };

    struct ScopeAndParent
    {
      Ref<const css::ScopeRule> ScopeRule;
      ScopeRuleIdentifier Parent;
    };

    struct ContainerQueryAndParent
    {
      Ref<const css::ContainerRule> ContainerRule;
      ContainerQueryIdentifier Parent;
    };

    struct DynamicMediaQueryRules
    {
      List<mq::MediaQueryList> MediaQueries;
      List<size_t> AffectedRulePositions;
      List<Ref<const StyleRule>> AffectedRules;
      bool RequiresFullReset {false};
      bool Result {true};

      void ShrinkToFit() noexcept
      {
        MediaQueries.shrink_to_fit();
        AffectedRulePositions.shrink_to_fit();
        AffectedRules.shrink_to_fit();
      }
    };

    struct IndexListHash
    {
      KRYS_NODISCARD size_t operator()(const List<size_t> &indexes) const noexcept
      {
        size_t seed = indexes.size();
        for (auto index : indexes)
        {
          seed = CombineFastHashes(seed, index);
        }
        return seed;
      }
    };

    AtomRuleMap _idRules;
    AtomRuleMap _classRules;
    AtomRuleMap _attributeLocalNameRules;
    AtomRuleMap _attributeLowercaseLocalNameRules;
    AtomRuleMap _tagLocalNameRules;
    AtomRuleMap _tagLowercaseLocalNameRules;
    AtomRuleMap _userAgentPartRules;
    RuleDataVector _linkPseudoClassRules;
    RuleDataVector _cuePseudoRules;
    RuleDataVector _hostPseudoClassRules;
    RuleDataVector _slottedPseudoElementRules;
    RuleDataVector _partPseudoElementRules;
    RuleDataVector _focusPseudoClassRules;
    RuleDataVector _focusVisiblePseudoClassRules;
    RuleDataVector _rootElementRules;
    RuleDataVector _universalRules;
    RuleFeatureSet _features;
    List<DynamicMediaQueryRules> _dynamicMediaQueryRules;
    HashMap<List<size_t>, Ref<const RuleSet>, IndexListHash> _mediaQueryInvalidationRuleSetCache;
    uint32 _ruleCount {0};

    List<CascadeLayer> _cascadeLayers;
    // This is a side vector to hold layer identifiers without bloating RuleData.
    List<CascadeLayerIdentifier> _cascadeLayerIdentifierForRulePosition;

    /// @brief Every at-rule that changes the resolver, in document order, to add again in layer order when
    /// a later build changes the layers.
    List<ResolverMutatingRule> _resolverMutatingRules;

    List<ContainerQueryAndParent> _containerQueries;
    List<ContainerQueryIdentifier> _containerQueryIdentifierForRulePosition;

    // @scope
    List<ScopeAndParent> _scopeRules;
    List<ScopeRuleIdentifier> _scopeRuleIdentifierForRulePosition;

    // @position-try
    HashMap<CSSOMStringAtom, RefPtr<const PositionTryRule>> _positionTryRules;

    bool _hasHostPseudoClassRulesMatchingInShadowTree {false};
    bool _hasViewportDependentMediaQueries {false};
    bool _hasHostOrScopePseudoClassRulesInUniversalBucket {false};

    RuleSet() noexcept;

  public:
    ~RuleSet() noexcept;

    KRYS_NODISCARD static Ref<RuleSet> Create() noexcept;

    void AddRule(const StyleRule &rule, uint32 selectorIndex, uint32 selectorListIndex) noexcept;

    static void AddToRuleSet(const CSSOMStringAtom &key, AtomRuleMap &map, const RuleData &ruleData) noexcept;

    void ShrinkToFit() noexcept;

    KRYS_NODISCARD bool HasViewportDependentMediaQueries() const noexcept
    {
      return _hasViewportDependentMediaQueries;
    }

    KRYS_NODISCARD Maybe<DynamicMediaQueryEvaluationChanges>
      EvaluateDynamicMediaQueryRules(const mq::MediaQueryEvaluator &evaluator) noexcept;

    KRYS_NODISCARD const RuleFeatureSet &Features() const noexcept
    {
      return _features;
    }

    KRYS_NODISCARD const RuleDataVector *IdRules(const CSSOMStringAtom &key) const noexcept
    {
      return Find(_idRules, key);
    }

    KRYS_NODISCARD const RuleDataVector *ClassRules(const CSSOMStringAtom &key) const noexcept
    {
      return Find(_classRules, key);
    }

    KRYS_NODISCARD const RuleDataVector *AttributeRules(const CSSOMStringAtom &key,
                                                        bool isHTMLName) const noexcept;

    KRYS_NODISCARD const RuleDataVector *TagRules(const CSSOMStringAtom &key, bool isHTMLName) const noexcept;

    KRYS_NODISCARD const RuleDataVector *UserAgentPartRules(const CSSOMStringAtom &key) const noexcept
    {
      return Find(_userAgentPartRules, key);
    }

    KRYS_NODISCARD const RuleDataVector *LinkPseudoClassRules() const noexcept
    {
      return &_linkPseudoClassRules;
    }

    KRYS_NODISCARD const RuleDataVector &CuePseudoRules() const noexcept
    {
      return _cuePseudoRules;
    }

    KRYS_NODISCARD const RuleDataVector &HostPseudoClassRules() const noexcept
    {
      return _hostPseudoClassRules;
    }

    KRYS_NODISCARD const RuleDataVector &SlottedPseudoElementRules() const noexcept
    {
      return _slottedPseudoElementRules;
    }

    KRYS_NODISCARD const RuleDataVector &PartPseudoElementRules() const noexcept
    {
      return _partPseudoElementRules;
    }

    KRYS_NODISCARD const RuleDataVector *FocusPseudoClassRules() const noexcept
    {
      return &_focusPseudoClassRules;
    }

    KRYS_NODISCARD const RuleDataVector *FocusVisiblePseudoClassRules() const noexcept
    {
      return &_focusVisiblePseudoClassRules;
    }

    KRYS_NODISCARD const RuleDataVector *RootElementRules() const noexcept
    {
      return &_rootElementRules;
    }

    KRYS_NODISCARD const RuleDataVector *UniversalRules() const noexcept
    {
      return &_universalRules;
    }

    KRYS_NODISCARD uint32 RuleCount() const noexcept
    {
      return _ruleCount;
    }

    KRYS_NODISCARD bool HasAttributeRules() const noexcept
    {
      return !_attributeLocalNameRules.empty();
    }

    KRYS_NODISCARD bool HasUserAgentPartRules() const noexcept
    {
      return !_userAgentPartRules.empty();
    }

    KRYS_NODISCARD bool HasHostPseudoClassRulesMatchingInShadowTree() const noexcept
    {
      return _hasHostPseudoClassRulesMatchingInShadowTree;
    }

    KRYS_NODISCARD bool HasHostOrScopePseudoClassRulesInUniversalBucket() const noexcept
    {
      return _hasHostOrScopePseudoClassRulesInUniversalBucket;
    }

    KRYS_NODISCARD CascadeLayerPriority CascadeLayerPriorityFor(const RuleData &ruleData) const noexcept;

    KRYS_NODISCARD bool HasContainerQueries() const noexcept
    {
      return !_containerQueries.empty();
    }

    /// @brief The query lists of the `@container` rules around @p ruleData, innermost first: each must have a
    /// true query for the rule to apply.
    KRYS_NODISCARD SmallList<const cq::ContainerQueryList *, 4>
      ContainerQueriesFor(const RuleData &ruleData) const noexcept;

    KRYS_NODISCARD List<Ref<const css::ContainerRule>> ContainerQueryRules() const noexcept;

    KRYS_NODISCARD bool HasScopeRules() const noexcept
    {
      return !_scopeRules.empty();
    }

    /// @brief The `@scope` rules around @p ruleData, outermost first.
    KRYS_NODISCARD SmallList<const css::ScopeRule *, 4>
      ScopeRulesFor(const RuleData &ruleData) const noexcept;

    KRYS_NODISCARD RefPtr<const PositionTryRule>
      PositionTryRuleForName(const CSSOMStringAtom &name) const noexcept;

  private:
    void AddRule(RuleData ruleData, CascadeLayerIdentifier cascadeLayerIdentifier,
                 ContainerQueryIdentifier containerQueryIdentifier, ScopeRuleIdentifier scopeRuleIdentifier,
                 RuleFeatureSet::CollectionContext *featureCollectionContext) noexcept;

    KRYS_NODISCARD CollectedMediaQueryChanges
      EvaluateDynamicMediaQueryRules(const mq::MediaQueryEvaluator &evaluator, size_t startIndex) noexcept;

    template <typename TFunction>
    void TraverseRuleDatas(TFunction function) noexcept;

    template <typename TFunction>
    void TraverseRuleDatas(TFunction function) const noexcept;

    KRYS_NODISCARD CascadeLayer &CascadeLayerForIdentifier(CascadeLayerIdentifier identifier) noexcept
    {
      return _cascadeLayers[identifier - 1];
    }

    KRYS_NODISCARD const CascadeLayer &
      CascadeLayerForIdentifier(CascadeLayerIdentifier identifier) const noexcept
    {
      return _cascadeLayers[identifier - 1];
    }

    KRYS_NODISCARD CascadeLayerPriority
      CascadeLayerPriorityForIdentifier(CascadeLayerIdentifier identifier) const noexcept;

    KRYS_NODISCARD static const RuleDataVector *Find(const AtomRuleMap &map,
                                                     const CSSOMStringAtom &key) noexcept
    {
      auto it = map.find(key);
      return it == map.end() ? nullptr : it->second.get();
    }
  };

  inline const RuleSet::RuleDataVector *RuleSet::AttributeRules(const CSSOMStringAtom &key,
                                                                bool isHTMLName) const noexcept
  {
    auto &rules = isHTMLName ? _attributeLowercaseLocalNameRules : _attributeLocalNameRules;
    return Find(rules, key);
  }

  inline const RuleSet::RuleDataVector *RuleSet::TagRules(const CSSOMStringAtom &key,
                                                          bool isHTMLName) const noexcept
  {
    auto &rules = isHTMLName ? _tagLowercaseLocalNameRules : _tagLocalNameRules;
    return Find(rules, key);
  }

  inline CascadeLayerPriority
    RuleSet::CascadeLayerPriorityForIdentifier(CascadeLayerIdentifier identifier) const noexcept
  {
    if (!identifier)
    {
      return CascadeLayerPriorityForUnlayered;
    }
    return CascadeLayerForIdentifier(identifier).Priority;
  }

  inline CascadeLayerPriority RuleSet::CascadeLayerPriorityFor(const RuleData &ruleData) const noexcept
  {
    if (_cascadeLayerIdentifierForRulePosition.size() <= ruleData.Position())
    {
      return CascadeLayerPriorityForUnlayered;
    }
    auto identifier = _cascadeLayerIdentifierForRulePosition[ruleData.Position()];
    return CascadeLayerPriorityForIdentifier(identifier);
  }

  inline SmallList<const cq::ContainerQueryList *, 4>
    RuleSet::ContainerQueriesFor(const RuleData &ruleData) const noexcept
  {
    if (_containerQueryIdentifierForRulePosition.size() <= ruleData.Position())
    {
      return {};
    }

    SmallList<const cq::ContainerQueryList *, 4> queries;

    auto identifier = _containerQueryIdentifierForRulePosition[ruleData.Position()];
    while (identifier)
    {
      auto &query = _containerQueries[identifier - 1];
      queries.push_back(&query.ContainerRule->ContainerQueries());
      identifier = query.Parent;
    }

    return queries;
  }
}
