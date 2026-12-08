#pragma once

#include "Krystal.Web/Css/Align/Computed/BaselineAlignmentPreference.hpp"
#include "Krystal.Web/Css/Align/Computed/LegacyPosition.hpp"
#include "Krystal.Web/Css/Align/Computed/OverflowPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include <tuple>

namespace krys::web::style
{
  namespace detail
  {
    template <typename T>
    constexpr inline bool IsPositionWithOverflow = false;

    template <typename P>
    constexpr inline bool IsPositionWithOverflow<css::specified::PositionWithOverflow<P>> = true;

    template <typename T>
    constexpr inline bool IsSpaceSeparatedTuple = false;

    template <typename... Ts>
    constexpr inline bool IsSpaceSeparatedTuple<css::SpaceSeparated<std::tuple<Ts...>>> = true;
  }

  /// @brief The computed alignment @p value specifies.
  template <typename Computed, typename Specified>
  KRYS_NODISCARD Computed ComputedAlignment(const Specified &value) noexcept
  {
    return krys::SwitchOn(value.Value,
                          [&](const auto &alternative) -> Computed
                          {
                            using A = remove_cvref_t<decltype(alternative)>;
                            if constexpr (SameType<A, css::specified::BaselinePosition>)
                            {
                              if (alternative.Last)
                              {
                                return {css::keywords::Baseline {},
                                        css::computed::BaselineAlignmentPreference {css::keywords::Last {}}};
                              }
                              return css::keywords::Baseline {};
                            }
                            else if constexpr (SameType<A, css::specified::LegacyAlignment>)
                            {
                              // The specified legacy position is the computed one's variant.
                              return {css::keywords::Legacy {}, alternative.Position};
                            }
                            else if constexpr (detail::IsPositionWithOverflow<A>)
                            {
                              return krys::SwitchOn(alternative.Position, [&](auto keyword) -> Computed
                                                    { return {keyword, alternative.Overflow}; });
                            }
                            else if constexpr (css::IsKeywordVariant<A>)
                            {
                              return krys::SwitchOn(alternative,
                                                    [](auto keyword) -> Computed { return keyword; });
                            }
                            else
                            {
                              return alternative;
                            }
                          });
  }
}
