#pragma once

#include "Krystal.Web/Css/Align/Computed/Internals/BaselineAlignmentPreference.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/LegacyAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/PositionWithOverflow.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed alignment @p value specifies.
  template <typename Computed, typename Specified>
  KRYS_NODISCARD Computed ComputedAlignment(const Specified &value) noexcept
  {
    return krys::SwitchOn(
      value.Value,
      [&](const auto &alternative) -> Computed
      {
        using A = remove_cvref_t<decltype(alternative)>;
        if constexpr (SameType<A, specified::BaselinePosition>)
        {
          if (alternative.Last)
          {
            return {keywords::Baseline {}, BaselineAlignmentPreference {keywords::Last {}}};
          }
          return keywords::Baseline {};
        }
        else if constexpr (SameType<A, specified::LegacyAlignment>)
        {
          return {keywords::Legacy {}, alternative.Position};
        }
        else if constexpr (specified::IsPositionWithOverflow<A>)
        {
          return krys::SwitchOn(alternative.Position,
                                [&](auto keyword) -> Computed { return {keyword, alternative.Overflow}; });
        }
        else if constexpr (IsKeywordVariant<A>)
        {
          return krys::SwitchOn(alternative, [](auto keyword) -> Computed { return keyword; });
        }
        else
        {
          return alternative;
        }
      });
  }
}
