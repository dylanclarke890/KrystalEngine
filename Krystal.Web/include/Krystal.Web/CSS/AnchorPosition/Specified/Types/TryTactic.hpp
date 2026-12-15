#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/TryTacticKeyword.hpp"
#include "Krystal.Web/CSS/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include <algorithm>

namespace krys::web::css::specified
{
  /// @brief The flips to try, each at most once, in the order given, which they're composed in.
  /// @note Not an `AnyOf`, which serialises its parts in the grammar's order: here the order is significant.
  /// @grammar <try-tactic> = flip-block || flip-inline || flip-start || flip-x || flip-y
  /// @see https://drafts.csswg.org/css-anchor-position-1/#typedef-position-try-fallbacks-try-tactic
  struct TryTactic
  {
    /// @brief The most flips there can be: each of them once.
    constexpr static uint8 Capacity = 5;

    /// @brief The flips, of which the first `Count` are given.
    Array<TryTacticKeyword, Capacity> Flips {};
    uint8 Count = 0;

    KRYS_NODISCARD constexpr const TryTacticKeyword *begin() const noexcept
    {
      return Flips.data();
    }

    KRYS_NODISCARD constexpr const TryTacticKeyword *end() const noexcept
    {
      return Flips.data() + Count;
    }

    KRYS_NODISCARD bool operator==(const TryTactic &other) const noexcept
    {
      return std::ranges::equal(*this, other);
    }
  };
}

namespace krys::web::css::traits
{
  /// @brief The flips given, each at most once.
  template <>
  struct Parse<specified::TryTactic>
  {
    KRYS_NODISCARD Maybe<specified::TryTactic> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };

  /// @brief Its flips, with spaces between them.
  template <>
  struct Serialise<specified::TryTactic>
  {
    void operator()(StringBuilder &, const specified::TryTactic &) noexcept;
  };

  /// @brief Depends on no computed style.
  template <>
  struct CollectDependencies<specified::TryTactic>
  {
    void operator()(ComputedStyleDependencies &, const specified::TryTactic &) noexcept
    {
    }
  };
}

namespace krys
{
  /// @brief Empty without flips, which a tactic always has.
  template <>
  struct MarkableTraits<web::css::specified::TryTactic>
  {
    KRYS_NODISCARD constexpr static bool IsEmptyValue(const web::css::specified::TryTactic &tactic) noexcept
    {
      return !tactic.Count;
    }

    KRYS_NODISCARD constexpr static web::css::specified::TryTactic EmptyValue() noexcept
    {
      return {};
    }
  };
}
