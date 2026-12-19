#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorEnums.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorList.hpp"
#include <tuple>

namespace krys::web::css
{
  class RuleEntry;
  class Selector;

  /// @brief Where the elements a rule can style are, relative to an element whose class, id, attribute or
  /// state changes, for one simple selector of the rule's complex selector. Invalidation visits only those
  /// elements. Each value's example has `.x` as the simple selector and `.s` as the subject.
  enum class MatchElement : uint8
  {
    /// @brief `.x`: the element itself.
    Subject,
    /// @brief `.x > .s`: its children.
    Parent,
    /// @brief `.x .s`: its descendants.
    Ancestor,
    /// @brief `.x + .s`: its next sibling.
    DirectSibling,
    /// @brief `.x ~ .s`: its later siblings.
    IndirectSibling,
    /// @brief `:nth-child(2 of .x)`: all its siblings.
    AnySibling,
    /// @brief `.x ~ .a > .s`: the children of its later siblings.
    ParentSibling,
    /// @brief `.x ~ .a .s`: the descendants of its later siblings.
    AncestorSibling,
    /// @brief `:nth-child(2 of .x) > .s`: the children of all its siblings.
    ParentAnySibling,
    /// @brief `:nth-child(2 of .x) .s`: the descendants of all its siblings.
    AncestorAnySibling,
    /// @brief `.s:has(> .x)`: its parent.
    HasChild,
    /// @brief `.s:has(.x)`: its ancestors.
    HasDescendant,
    /// @brief `.s:has(~ .x)`: its earlier siblings.
    HasSibling,
    /// @brief `.s:has(~ .a .x)`: the earlier siblings of its ancestors.
    HasSiblingDescendant,
    /// @brief `.s:has(~ :is(.x ~ .a))`: all its siblings.
    HasAnySibling,
    /// @brief `:has(> .x) > .s`: its siblings and itself.
    HasChildParent,
    /// @brief `:has(> .x) .s`: its parent's descendants.
    HasChildAncestor,
    /// @brief `:has(.x) > .s`: the children of its ancestors.
    HasDescendantParent,
    /// @brief `:has(.x) .s` and other `:has()` left of the subject: found through the `:has()` anchors.
    HasNonSubject,
    /// @brief `:has(:is(.x .a))`: a selector argument that reaches outside the `:has()` argument, so any
    /// element may be affected.
    HasScopeBreaking,
    /// @brief `:host(.x) .s`: the host's shadow tree.
    Host,
    /// @brief `::slotted(.x)`: the element, through the slot it's assigned to.
    HostChild,
  };

  consteval MatchElement MaxEnumValue(MatchElement) noexcept
  {
    return MatchElement::HostChild;
  }

  constexpr uint32 MatchElementCount = static_cast<uint32>(MaxEnumValue(MatchElement {})) + 1;

  /// @brief Whether a simple selector is inside an odd number of `:not()`, so that it matching unstyles.
  enum class IsNegation : bool
  {
    No,
    Yes,
  };

  /// @brief Whether a simple selector is in a selector argument inside `:has()`, where a combinator can
  /// reach outside the `:has()` argument.
  enum class CanBreakScope : bool
  {
    No,
    Yes,
  };

  /// @brief Whether a `:has()` argument has a combinator that reaches outside it.
  enum class DoesBreakScope : bool
  {
    No,
    Yes,
  };

  /// @brief A complex selector of a style rule that has some feature, and where the elements a change to the
  /// feature can affect are.
  struct RuleFeature
  {
    RefPtr<const css::StyleRule> StyleRule;
    /// @brief As `RuleEntry::SelectorIndex()`.
    uint16 SelectorIndex;
    /// @brief As `RuleEntry::SelectorListIndex()`.
    uint16 SelectorListIndex;
    css::MatchElement MatchElement;
    css::IsNegation IsNegation;

    RuleFeature(const RuleEntry &entry, css::MatchElement matchElement, css::IsNegation isNegation) noexcept;
  };

  static_assert(sizeof(RuleFeature) <= 16);

  /// @brief A rule feature with a selector to test the elements it may affect with, for features whose
  /// presence alone doesn't decide a match: an attribute selector, or a `:has()` argument.
  struct RuleFeatureWithInvalidationSelector : public RuleFeature
  {
    SelectorList InvalidationSelector;

    RuleFeatureWithInvalidationSelector(const RuleEntry &entry, css::MatchElement matchElement,
                                        css::IsNegation isNegation,
                                        SelectorList invalidationSelector) noexcept;
  };

  /// @brief A pseudo-class, how the compound selector it's in is narrowed down (`InvalidationKeyType`) and
  /// the name that does it.
  using PseudoClassInvalidationKey = Tuple<uint32, uint8, CSSOMStringAtom>;

  struct PseudoClassInvalidationKeyHash
  {
    KRYS_NODISCARD size_t operator()(const PseudoClassInvalidationKey &key) const noexcept
    {
      return FastHash<PseudoClassInvalidationKey> {}(key);
    }
  };

  using RuleFeatureVector = List<RuleFeature>;

  /// @brief A complex selector compared and hashed without pseudo-elements that aren't elements, as `.a`
  /// and `.a::before` are invalidated by the same changes.
  struct SelectorDeduplicationKey
  {
    const css::Selector *Selector;
    size_t CachedHash;

    explicit SelectorDeduplicationKey(const css::Selector &selector) noexcept;

    KRYS_NODISCARD bool operator==(const SelectorDeduplicationKey &other) const noexcept;
  };

  struct SelectorDeduplicationKeyHash
  {
    KRYS_NODISCARD size_t operator()(const SelectorDeduplicationKey &key) const noexcept
    {
      return key.CachedHash;
    }
  };

  /// @brief What style invalidation needs to know about a rule set's selectors: which ids, classes,
  /// attributes and pseudo-classes they use, and for each, the rules and where the elements a change can
  /// affect are.
  struct RuleFeatureSet
  {
    /// @brief State kept while the features of one rule set are collected.
    struct CollectionContext
    {
      /// @brief The selectors collected, so a selector repeated with only another pseudo-element is
      /// collected once.
      HashSet<SelectorDeduplicationKey, SelectorDeduplicationKeyHash> SelectorDeduplicationSet;
    };

    template <typename T>
    using AtomMap = HashMap<CSSOMStringAtom, UniquePtr<T>>;
    template <typename T>
    using PseudoClassMap = HashMap<PseudoClassInvalidationKey, UniquePtr<T>, PseudoClassInvalidationKeyHash>;

    HashSet<CSSOMStringAtom> IdsInRules;
    /// @brief Ids in a compound selector left of a child or descendant combinator.
    HashSet<CSSOMStringAtom> IdsMatchingAncestorsInRules;
    HashSet<CSSOMStringAtom> AttributeLowercaseLocalNamesInRules;
    HashSet<CSSOMStringAtom> AttributeLocalNamesInRules;
    /// @brief Attributes `attr()` reads in `content`, in lowercase.
    HashSet<CSSOMStringAtom> ContentAttributeNamesInRules;
    /// @brief Ids only where a change affects more than the element and its descendants (`:has()`, siblings
    /// through `:nth-child()`, `:host()` and `::slotted()`); otherwise the sets above are enough.
    AtomMap<RuleFeatureVector> IdRules;
    AtomMap<RuleFeatureVector> ClassRules;
    /// @brief By lowercase local name.
    AtomMap<List<RuleFeatureWithInvalidationSelector>> AttributeRules;
    PseudoClassMap<RuleFeatureVector> PseudoClassRules;
    /// @brief By the key of each `:has()` argument's rightmost compound selector.
    PseudoClassMap<List<RuleFeatureWithInvalidationSelector>> HasPseudoClassRules;
    /// @brief Rules with a `:has()` argument that reaches outside it.
    List<RuleFeature> ScopeBreakingHasPseudoClassRules;
    HashSet<CSSOMStringAtom> ClassesAffectingHost;
    HashSet<CSSOMStringAtom> AttributesAffectingHost;
    HashSet<SelectorPseudoClass> PseudoClassesAffectingHost;
    HashSet<SelectorPseudoClass> PseudoClasses;
    Array<bool, MatchElementCount> UsedMatchElements {};
    bool UsesFirstLineRules {false};
    bool UsesFirstLetterRules {false};
    bool HasStartingStyleRules {false};

    void Add(const RuleFeatureSet &other) noexcept;

    void Clear() noexcept;

    void ShrinkToFit() noexcept;

    /// @brief Collects the features of @p entry's selector, and of the `<scope-start>` and `<scope-end>`
    /// selectors of the `@scope` rules around it, @p scopeRules.
    void CollectFeatures(CollectionContext &collectionContext, const RuleEntry &entry,
                         Span<const ScopeRule *const> scopeRules = {}) noexcept;

    /// @brief Records that `attr()` in `content` reads @p attributeName.
    void RegisterContentAttribute(const CSSOMStringAtom &attributeName) noexcept;

    KRYS_NODISCARD bool UsesHasPseudoClass() const noexcept;

    KRYS_NODISCARD bool UsesMatchElement(css::MatchElement matchElement) const noexcept
    {
      return UsedMatchElements[ToUnderlying(matchElement)];
    }

    void SetUsesMatchElement(css::MatchElement matchElement) noexcept
    {
      UsedMatchElements[ToUnderlying(matchElement)] = true;
    }
  };

  /// @brief Whether @p matchElement is for a simple selector in or affected by a `:has()` argument.
  KRYS_NODISCARD bool IsHasPseudoClassMatchElement(MatchElement matchElement) noexcept;

  /// @brief Which elements, relative to the `:has()` anchor, the relative selector @p hasSelector can match.
  KRYS_NODISCARD MatchElement ComputeHasPseudoClassMatchElement(const css::Selector &hasSelector) noexcept;

  /// @brief What narrows down the elements a pseudo-class's change can affect, most narrowing first.
  enum class InvalidationKeyType : uint8
  {
    Universal = 1,
    Class,
    Id,
    Attribute,
    Tag,
  };

  KRYS_NODISCARD PseudoClassInvalidationKey MakePseudoClassInvalidationKey(
    SelectorPseudoClass pseudoClass, InvalidationKeyType keyType, const CSSOMStringAtom &keyString) noexcept;

  KRYS_NODISCARD PseudoClassInvalidationKey
    MakePseudoClassInvalidationKey(SelectorPseudoClass pseudoClass, InvalidationKeyType keyType) noexcept;

  /// @brief Whether attribute selectors on @p name are rare enough not to key invalidation: `class`, `id`
  /// and `style` change in other ways.
  KRYS_NODISCARD bool UnlikelyToHaveSelectorForAttribute(const CSSOMStringAtom &name) noexcept;

  KRYS_NODISCARD inline bool IsUniversalInvalidation(const PseudoClassInvalidationKey &key) noexcept
  {
    return static_cast<InvalidationKeyType>(std::get<1>(key)) == InvalidationKeyType::Universal;
  }

  inline bool RuleFeatureSet::UsesHasPseudoClass() const noexcept
  {
    for (uint32 i = 0; i < MatchElementCount; ++i)
    {
      if (UsedMatchElements[i] && IsHasPseudoClassMatchElement(static_cast<css::MatchElement>(i)))
      {
        return true;
      }
    }
    return false;
  }
}
