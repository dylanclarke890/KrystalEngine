#pragma once

#include "Krystal.Web/Css/Modules/Align/Computed/BaselineAlignmentPreference.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/LegacyPosition.hpp"
#include "Krystal.Web/Css/Modules/Align/Computed/OverflowPosition.hpp"
#include "Krystal.Web/Css/Modules/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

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
    constexpr inline bool IsSpaceSeparatedTuple<css::SpaceSeparatedTuple<Ts...>> = true;
  }

  /// @brief The computed alignment @p value specifies, its position passed through @p resolvePosition (which
  /// flips self positions for position-try fallbacks).
  template <typename Computed, typename Specified, typename F>
  KRYS_NODISCARD Computed ComputedAlignment(const Specified &value, F &&resolvePosition) noexcept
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
                              auto position = resolvePosition(alternative.Position);
                              return krys::SwitchOn(position, [&](auto keyword) -> Computed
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

  /// @brief The computed alignment @p value is, or @p fallback when it isn't the typed value.
  template <typename Computed, typename Specified, typename F>
  KRYS_NODISCARD Computed ConvertAlignment(BuilderState &state, const css::Value &value, Computed fallback,
                                           F &&resolvePosition) noexcept
  {
    const auto *typed = RequiredDowncast<css::TypedValue<Specified>>(state, value);
    if (!typed)
    {
      return fallback;
    }
    return ComputedAlignment<Computed>(typed->Get(), std::forward<F>(resolvePosition));
  }

  /// @brief @p value as the other self-alignment's specified value (position-try's `flip-start` applies
  /// `justify-self` to `align-self` and back), its position through @p flip; null when that position has no
  /// counterpart.
  template <typename To, typename From, typename F>
  KRYS_NODISCARD Maybe<To> RetypedSelfAlignment(const From &value, F &&flip) noexcept
  {
    using Positioned = typename To::Positioned;
    using Position = typename Positioned::PositionType;
    return krys::SwitchOn(
      value.Value,
      [&](const auto &alternative) -> Maybe<To>
      {
        using A = remove_cvref_t<decltype(alternative)>;
        if constexpr (detail::IsPositionWithOverflow<A>)
        {
          auto position = css::KeywordAlternative<Position>(flip(css::KeywordOf(alternative.Position)));
          if (!position)
          {
            return null;
          }
          return To {Positioned {.Overflow = alternative.Overflow, .Position = *position}};
        }
        else
        {
          return To {alternative};
        }
      });
  }

  /// @brief The specified value of the computed alignment @p value.
  template <typename Specified, typename Computed>
  KRYS_NODISCARD Ref<css::Value> CreateAlignment(const Computed &value) noexcept
  {
    using V = decltype(Specified::Value);
    using Positioned = typename Specified::Positioned;
    using Position = typename Positioned::PositionType;
    auto specified = value.SwitchOn(
      [](const auto &piece) -> V
      {
        using A = remove_cvref_t<decltype(piece)>;
        if constexpr (SameType<A, css::keywords::Baseline>)
        {
          return css::specified::BaselinePosition {};
        }
        else if constexpr (detail::IsSpaceSeparatedTuple<A>)
        {
          using First = remove_cvref_t<decltype(get<0>(piece))>;
          if constexpr (SameType<First, css::keywords::Last>)
          {
            return css::specified::BaselinePosition {.Last = css::keywords::Last {}};
          }
          else if constexpr (SameType<First, css::keywords::Legacy>)
          {
            return css::specified::LegacyAlignment {.Position =
                                                      css::specified::LegacyPosition {get<1>(piece)}};
          }
          else
          {
            return Positioned {.Overflow = css::specified::OverflowPosition {get<0>(piece)},
                               .Position = Position {get<1>(piece)}};
          }
        }
        else if constexpr (css::HasAlternative<V, A>)
        {
          return piece;
        }
        else if constexpr (css::HasAlternative<Position, A>)
        {
          return Positioned {.Position = Position {piece}};
        }
        else
        {
          static_assert(css::HasAlternative<css::specified::ContentDistribution, A>);
          return css::specified::ContentDistribution {piece};
        }
      });
    return css::TypedValue<Specified>::Create(Specified {krys::move(specified)});
  }
}
