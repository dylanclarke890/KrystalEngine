#pragma once

#include "Krystal.Web/Css/Align/Computed/Internals/PackedAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/LegacyAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::computed
{
  namespace detail
  {
    /// @brief @p keyword as it computes: `flex-start` and `flex-end` to `flow-start` and `flow-end`, whose
    /// legacy value aliases they are.
    // https://drafts.csswg.org/css-align/#valdef-self-position-flex-start
    template <typename K>
    KRYS_NODISCARD constexpr auto ComputedAlignmentKeyword(K keyword) noexcept
    {
      if constexpr (SameType<K, keywords::FlexStart>)
      {
        return keywords::FlowStart {};
      }
      else if constexpr (SameType<K, keywords::FlexEnd>)
      {
        return keywords::FlowEnd {};
      }
      else
      {
        return keyword;
      }
    }

    /// @brief The computed alignment for @p value, a part of a specified alignment. @p Positional is whether
    /// it's the position of a `PositionalAlignment`, which @p overflow goes with.
    template <typename Computed, bool Positional, typename A>
    KRYS_NODISCARD Computed ComputedAlignmentOf(const A &value,
                                                const Maybe<specified::OverflowPosition> &overflow) noexcept
    {
      if constexpr (SameType<A, specified::BaselinePosition>)
      {
        if (value.Preference() && HoldsAlternative<keywords::Last>(*value.Preference()))
        {
          return {keywords::Baseline {}, BaselineAlignmentPreference {keywords::Last {}}};
        }
        return keywords::Baseline {};
      }
      else if constexpr (SameType<A, specified::LegacyAlignment>)
      {
        return {keywords::Legacy {},
                Maybe<specified::LegacyPosition> {value.template Get<specified::LegacyPosition>()}};
      }
      else if constexpr (specified::IsPositionalAlignment<A>)
      {
        return ComputedAlignmentOf<Computed, true>(value.Position(), value.Overflow());
      }
      else if constexpr (VariantLike<A>)
      {
        return krys::SwitchOn(value, [&](const auto &alternative) -> Computed
                              { return ComputedAlignmentOf<Computed, Positional>(alternative, overflow); });
      }
      else if constexpr (Positional)
      {
        return {ComputedAlignmentKeyword(value), overflow};
      }
      else
      {
        return ComputedAlignmentKeyword(value);
      }
    }
  }

  /// @brief The computed alignment @p value specifies.
  template <typename Computed, typename Specified>
  KRYS_NODISCARD Computed ComputedAlignment(const Specified &value) noexcept
  {
    return detail::ComputedAlignmentOf<Computed, false>(value, null);
  }
}
