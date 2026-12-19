#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/CSS/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/CSS/Conditional/ContainerQuery.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQuery.hpp"
#include "Krystal.Web/CSS/Resolution/Invalidation/RuleFeature.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleEntry.hpp"
#include <limits>

namespace krys::web::css::mq
{
  class MediaQueryEvaluator;
}

namespace krys::web::css
{
  class RuleSet;

  /// @brief A cascade layer's place in the layer order: a higher priority wins.
  /// @see https://drafts.csswg.org/css-cascade-5/#layer-ordering
  using CascadeLayerPriority = uint16;

  struct RuleSetAndNegation
  {
    RefPtr<const css::RuleSet> RuleSet;
    css::IsNegation IsNegation {css::IsNegation::No};
  };

  using InvalidationRuleSetVector = SmallList<RuleSetAndNegation, 1>;

  /// @brief A rule set's buckets that are looked up by a name the element has.
  enum class KeyedRuleBucket : uint8
  {
    /// @brief By the subject's id selector.
    Id,
    /// @brief By one of the subject's class selectors, the one with the fewest rules when it was added.
    Class,
    /// @brief By the local name of one of the subject's attribute selectors, as written.
    AttributeName,
    /// @brief By the same local name in lowercase, for HTML elements in HTML documents.
    AttributeNameLowercase,
    /// @brief By the local name of the subject's type selector, as written.
    TagName,
    /// @brief By the same local name in lowercase, for HTML elements in HTML documents.
    TagNameLowercase,
    /// @brief By the name of the subject's user agent part pseudo-element.
    UserAgentPart,
  };

  consteval KeyedRuleBucket MaxEnumValue(KeyedRuleBucket) noexcept
  {
    return KeyedRuleBucket::UserAgentPart;
  }

  /// @brief A rule set's buckets that are looked in whole, for elements in some state or for every element.
  enum class RuleBucket : uint8
  {
    /// @brief Subjects with `:link`, `:visited` or `:any-link`, for links.
    Link,
    /// @brief Subjects with `:focus`, for focused elements.
    Focus,
    /// @brief Subjects with `:focus-visible`, for elements matching it.
    FocusVisible,
    /// @brief Subjects with `:root`, for the document element.
    Root,
    /// @brief Subjects with `:host`, for shadow hosts.
    Host,
    /// @brief Subjects with `::slotted()`, for slotted elements.
    Slotted,
    /// @brief Subjects with `::part()`, for elements in shadow trees with parts.
    Part,
    /// @brief Subjects with `::cue`, for WebVTT cues.
    Cue,
    /// @brief Every other subject.
    Universal,
  };

  consteval RuleBucket MaxEnumValue(RuleBucket) noexcept
  {
    return RuleBucket::Universal;
  }

  /// @brief The style rules of some style sheets, one entry per complex selector, with the cascade layers,
  /// `@container` and `@scope` rules around them.
  ///
  /// Each entry goes in one bucket, chosen by the rightmost compound selector (the subject), so matching an
  /// element looks only at the buckets for its id, classes, attributes, name and state. Media queries are
  /// evaluated when the set is built; when one that can change gives another result, the set is built again.
  class RuleSet : public RefCounted<RuleSet>
  {
    friend class RuleSetBuilder;
    KRYS_NON_COPYABLE(RuleSet);

  public:
    using RuleEntryList = SmallList<RuleEntry, 1>;
    using CascadeLayerId = uint32;
    using ContainerRuleId = uint32;
    using ScopeRuleId = uint32;

    constexpr static auto CascadeLayerPriorityForPresentationalHints =
      std::numeric_limits<CascadeLayerPriority>::min();
    constexpr static auto CascadeLayerPriorityForUnlayered = std::numeric_limits<CascadeLayerPriority>::max();

  private:
    constexpr static size_t KeyedBucketCount = static_cast<size_t>(MaxEnumValue(KeyedRuleBucket {})) + 1;
    constexpr static size_t BucketCount = static_cast<size_t>(MaxEnumValue(RuleBucket {})) + 1;

    using KeyedRules = HashMap<CSSOMStringAtom, RuleEntryList>;

    /// @brief The grouping rules around a style rule; 0 is none.
    struct RuleContext
    {
      CascadeLayerId Layer {0};
      ContainerRuleId ContainerRule {0};
      ScopeRuleId ScopeRule {0};

      KRYS_NODISCARD bool operator==(const RuleContext &) const noexcept = default;
    };

    struct CascadeLayer
    {
      CascadeLayerId Parent {0};
      CascadeLayerPriority Priority {0};
    };

    /// @brief A named layer, by the layer it's in and its last name segment.
    struct CascadeLayerKey
    {
      CascadeLayerId Parent;
      CSSOMStringAtom Name;

      KRYS_NODISCARD bool operator==(const CascadeLayerKey &) const noexcept = default;
    };

    struct CascadeLayerKeyHash
    {
      KRYS_NODISCARD size_t operator()(const CascadeLayerKey &key) const noexcept
      {
        return CombineFastHashes(FastHash<uint32> {}(key.Parent), key.Name);
      }
    };

    template <typename TRule>
    struct NestedRule
    {
      Ref<const TRule> Rule;
      uint32 Parent;
    };

    /// @brief An at-rule that defines something for the resolver (fonts, keyframes, counter styles,
    /// registered properties), with the layer it's in.
    struct LayeredAtRule
    {
      Ref<css::Rule> Rule;
      CascadeLayerId Layer;
    };

    /// @brief A media query list that decided which rules the set holds, and its result then.
    struct EvaluatedMediaQuery
    {
      mq::MediaQueryList Queries;
      bool Result;
    };

    Array<KeyedRules, KeyedBucketCount> _keyedRules;
    Array<RuleEntryList, BucketCount> _rules;
    RuleFeatureSet _features;
    uint32 _ruleCount {0};

    /// @brief Indexed by `RuleEntry::ContextId()`; the first is the empty context.
    List<RuleContext> _ruleContexts {RuleContext {}};
    /// @brief Indexed by id - 1, in the order they were first declared, so a layer comes after its parent.
    List<CascadeLayer> _cascadeLayers;
    HashMap<CascadeLayerKey, CascadeLayerId, CascadeLayerKeyHash> _cascadeLayerIds;
    /// @brief Indexed by id - 1.
    List<NestedRule<css::ContainerRule>> _containerRules;
    /// @brief Indexed by id - 1.
    List<NestedRule<css::ScopeRule>> _scopeRules;
    /// @brief In order of appearance.
    List<LayeredAtRule> _layeredAtRules;
    HashMap<CSSOMStringAtom, RefPtr<const PositionTryRule>> _positionTryRules;
    /// @brief The media queries evaluated while building whose results can change, such as those on the
    /// viewport's size.
    List<EvaluatedMediaQuery> _changeableMediaQueries;

    bool _hasViewportDependentMediaQueries {false};
    bool _hasHostPseudoClassRulesMatchingInShadowTree {false};
    bool _hasHostOrScopePseudoClassRulesInUniversalBucket {false};

    RuleSet() noexcept;

  public:
    ~RuleSet() noexcept;

    KRYS_NODISCARD static Ref<RuleSet> Create() noexcept;

    /// @brief Adds a complex selector of @p rule outside any grouping rule, without collecting its features,
    /// as invalidation rule sets are built.
    void AddRule(const StyleRule &rule, uint32 selectorIndex, uint32 selectorListIndex) noexcept;

    void ShrinkToFit() noexcept;

    KRYS_NODISCARD uint32 RuleCount() const noexcept
    {
      return _ruleCount;
    }

    KRYS_NODISCARD const RuleFeatureSet &Features() const noexcept
    {
      return _features;
    }

    /// @brief The rules in @p bucket for @p key, if any.
    KRYS_NODISCARD const RuleEntryList *Rules(KeyedRuleBucket bucket,
                                              const CSSOMStringAtom &key) const noexcept
    {
      auto &rules = _keyedRules[static_cast<size_t>(bucket)];
      auto it = rules.find(key);
      return it == rules.end() ? nullptr : &it->second;
    }

    KRYS_NODISCARD const RuleEntryList &Rules(RuleBucket bucket) const noexcept
    {
      return _rules[static_cast<size_t>(bucket)];
    }

    KRYS_NODISCARD bool HasRules(KeyedRuleBucket bucket) const noexcept
    {
      return !_keyedRules[static_cast<size_t>(bucket)].empty();
    }

    /// @brief Whether a media query whose result decided which rules the set holds depends on the viewport.
    KRYS_NODISCARD bool HasViewportDependentMediaQueries() const noexcept
    {
      return _hasViewportDependentMediaQueries;
    }

    /// @brief Whether a media query whose result decided which rules the set holds gives another result with
    /// @p evaluator, so the set must be built again.
    KRYS_NODISCARD bool MediaQueryResultsChanged(const mq::MediaQueryEvaluator &evaluator) const noexcept;

    /// @brief Whether a `:host` selector can match the host from inside its shadow tree, such as in
    /// `:host .a`.
    KRYS_NODISCARD bool HasHostPseudoClassRulesMatchingInShadowTree() const noexcept
    {
      return _hasHostPseudoClassRulesMatchingInShadowTree;
    }

    /// @brief Whether a rule in the universal bucket has `:host` or `:scope` in its subject.
    KRYS_NODISCARD bool HasHostOrScopePseudoClassRulesInUniversalBucket() const noexcept
    {
      return _hasHostOrScopePseudoClassRulesInUniversalBucket;
    }

    KRYS_NODISCARD CascadeLayerPriority CascadeLayerPriorityFor(const RuleEntry &entry) const noexcept
    {
      return CascadeLayerPriorityFor(_ruleContexts[entry.ContextId()].Layer);
    }

    KRYS_NODISCARD bool HasContainerQueries() const noexcept
    {
      return !_containerRules.empty();
    }

    /// @brief The query lists of the `@container` rules around @p entry, innermost first: each must have a
    /// true query for the rule to apply.
    KRYS_NODISCARD SmallList<const cq::ContainerQueryList *, 4>
      ContainerQueriesFor(const RuleEntry &entry) const noexcept;

    KRYS_NODISCARD List<Ref<const css::ContainerRule>> ContainerQueryRules() const noexcept;

    KRYS_NODISCARD bool HasScopeRules() const noexcept
    {
      return !_scopeRules.empty();
    }

    /// @brief The `@scope` rules around @p entry, outermost first.
    KRYS_NODISCARD SmallList<const css::ScopeRule *, 4> ScopeRulesFor(const RuleEntry &entry) const noexcept;

    /// @brief The last `@position-try` rule named @p name in layer order.
    KRYS_NODISCARD RefPtr<const PositionTryRule>
      PositionTryRuleForName(const CSSOMStringAtom &name) const noexcept;

  private:
    void AddRule(const StyleRule &rule, uint32 selectorIndex, uint32 selectorListIndex,
                 EnumSet<UsedRuleType> usedRuleTypes, RuleContext context,
                 RuleFeatureSet::CollectionContext *featureCollectionContext) noexcept;

    /// @brief The id of @p context, reusing the last one added when it's the same.
    KRYS_NODISCARD RuleContextId ContextIdFor(RuleContext context) noexcept;

    /// @brief Puts @p entry in the bucket its subject belongs in.
    void AddToBucket(RuleEntry entry) noexcept;

    KRYS_NODISCARD CascadeLayerPriority CascadeLayerPriorityFor(CascadeLayerId layer) const noexcept
    {
      return layer ? _cascadeLayers[layer - 1].Priority : CascadeLayerPriorityForUnlayered;
    }
  };
}
