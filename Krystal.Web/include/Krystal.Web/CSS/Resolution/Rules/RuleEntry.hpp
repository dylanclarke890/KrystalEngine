#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/CSSOM/Rule.hpp"
#include "Krystal.Web/CSS/Pseudo/PropertyAllowlist.hpp"
#include "Krystal.Web/CSS/Selectors/SelectorFilter.hpp"

namespace krys::web::css
{
  /// @brief The rule types a matched rule comes from that change how its declarations apply.
  enum class UsedRuleType : uint8
  {
    /// @brief Inside `@starting-style`: it applies only to an element's before-change style.
    StartingStyle,
  };

  consteval UsedRuleType MaxEnumValue(UsedRuleType) noexcept
  {
    return UsedRuleType::StartingStyle;
  }

  /// @brief For a complex selector that is one simple selector, what finding it in its rule set bucket proves
  /// about an HTML element: that the selector matches, with the specificity of that simple selector.
  enum class BucketMatch : uint8
  {
    /// @brief The bucket doesn't prove a match; the selector checker decides.
    None,
    /// @brief `*`: specificity (0, 0, 0).
    Universal,
    /// @brief An id selector: specificity (1, 0, 0).
    Id,
    /// @brief A class selector or a pseudo-class with its own bucket: specificity (0, 1, 0).
    Class,
    /// @brief A type selector in the HTML or any namespace: specificity (0, 0, 1).
    Type,
  };

  consteval BucketMatch MaxEnumValue(BucketMatch) noexcept
  {
    return BucketMatch::Type;
  }

  /// @brief The specificity a bucket match proves, packed as in `SelectorSpecificityIncrement`.
  KRYS_NODISCARD uint32 SpecificityOf(BucketMatch match) noexcept;

  /// @brief Indexes a rule set's table of the grouping rules around a style rule (its cascade layer,
  /// `@container` and `@scope` rules); 0 is none of them.
  using RuleContextId = uint32;

  /// @brief One complex selector of a style rule as a rule set stores it: where the rule comes in the order
  /// of appearance and the grouping rules around it, plus what matching works out from the selector once.
  class RuleEntry
  {
  public:
    /// @brief The most components a style rule's selector list can have, as the entry keeps an index into it
    /// in 16 bits. Longer lists are split into several rules.
    constexpr static uint32 MaximumSelectorComponentCount = 8'192;

    /// @brief The highest context id an entry can hold.
    constexpr static RuleContextId MaximumContextId = (1u << 23) - 1;

  private:
    RefPtr<const css::StyleRule> _styleRule;
    SelectorFilter::Hashes _ancestorHashes;
    uint32 _position;
    uint16 _selectorIndex;
    uint16 _selectorListIndex;
    uint32 _contextId : 23;
    uint32 _bucketMatch : 3;
    uint32 _propertyAllowlist : 3;
    uint32 _canMatchPseudoElement : 1;
    uint32 _isStartingStyle : 1;
    uint32 _isEnabled : 1;

  public:
    /// @param selectorIndex The index in @p styleRule's selector list of the complex selector's first
    /// component.
    /// @param selectorListIndex The complex selector's index among those of the list.
    /// @param position The rule's place in its rule set's order of appearance.
    RuleEntry(const css::StyleRule &styleRule, uint32 selectorIndex, uint32 selectorListIndex,
              uint32 position, RuleContextId contextId, EnumSet<UsedRuleType> usedRuleTypes) noexcept;

    KRYS_NODISCARD const css::StyleRule &StyleRule() const noexcept
    {
      return *_styleRule;
    }

    /// @brief The rightmost component of the complex selector.
    KRYS_NODISCARD const css::Selector *Selector() const noexcept;

    KRYS_NODISCARD uint32 SelectorIndex() const noexcept
    {
      return _selectorIndex;
    }

    KRYS_NODISCARD uint32 SelectorListIndex() const noexcept
    {
      return _selectorListIndex;
    }

    KRYS_NODISCARD uint32 Position() const noexcept
    {
      return _position;
    }

    KRYS_NODISCARD RuleContextId ContextId() const noexcept
    {
      return _contextId;
    }

    KRYS_NODISCARD css::BucketMatch BucketMatch() const noexcept
    {
      return static_cast<css::BucketMatch>(_bucketMatch);
    }

    KRYS_NODISCARD PropertyAllowlist GetPropertyAllowlist() const noexcept
    {
      return static_cast<PropertyAllowlist>(_propertyAllowlist);
    }

    KRYS_NODISCARD bool CanMatchPseudoElement() const noexcept
    {
      return _canMatchPseudoElement;
    }

    KRYS_NODISCARD EnumSet<UsedRuleType> UsedRuleTypes() const noexcept
    {
      if (_isStartingStyle)
      {
        return UsedRuleType::StartingStyle;
      }
      return {};
    }

    /// @brief Whether the media queries around the rule match. Only rule sets with media queries they
    /// evaluate again change it.
    KRYS_NODISCARD bool IsEnabled() const noexcept
    {
      return _isEnabled;
    }

    void SetEnabled(bool value) noexcept
    {
      _isEnabled = value;
    }

    /// @brief Hashes of identifiers some ancestor must have for the selector to match, for the selector
    /// filter, ending at the first zero.
    KRYS_NODISCARD const SelectorFilter::Hashes &AncestorHashes() const noexcept
    {
      return _ancestorHashes;
    }

    /// @brief Stops the selector filter rejecting the rule, for selectors that match across shadow
    /// boundaries, where the filter doesn't hold the ancestors.
    void DisableAncestorFilter() noexcept
    {
      _ancestorHashes = {};
    }
  };
}
