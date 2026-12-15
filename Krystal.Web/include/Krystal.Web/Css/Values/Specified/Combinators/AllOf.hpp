#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Utils/Apply.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Parts.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include <cstddef>
#include <utility>

namespace krys::web::css::specified
{
  /// @brief All of @p Ts, in any order: the `&&` of a grammar, such as `legacy && [ left | right | center ]`.
  /// They're kept, and serialised, in the order the grammar gives them. A part that is a `Maybe` is a `?`,
  /// and can be missing. A value made of it is a strong type derived from it:
  /// `struct X : AllOf<...> { using AllOf::AllOf; };`.
  // https://drafts.csswg.org/css-values-4/#comb-all
  template <typename... Ts>
  struct AllOf
  {
    static_assert(sizeof...(Ts) >= 2uz, "An AllOf has at least two parts.");

    AggregateTuple<Ts...> Parts;

    constexpr AllOf(Ts... parts) noexcept : Parts {krys::move(parts)...}
    {
    }

    /// @brief The part that is a @p T.
    template <SameAsAnyOf<Ts...> T>
    KRYS_NODISCARD constexpr const T &Get() const noexcept
    {
      return get<detail::IndexOfPart<T, Ts...>()>(Parts);
    }

    /// @brief Part @p I.
    template <size_t I>
    KRYS_NODISCARD constexpr const auto &Get() const noexcept
    {
      return get<I>(Parts);
    }

    KRYS_NODISCARD bool operator==(const AllOf &) const noexcept = default;
  };

  namespace detail
  {
    /// @brief Parses a @p T derived from `AllOf<Ts...>` (@p TBase).
    template <typename T, typename TBase>
    struct ParseAllOf;

    template <typename T, typename... Ts>
    struct ParseAllOf<T, AllOf<Ts...>>
    {
      KRYS_NODISCARD Maybe<T> operator()(TokenRange &tokens, PropertyParserState &state,
                                         const NumberParsingOptions &) noexcept
      {
        auto copy = tokens;
        AggregateTuple<AnyOrderSlot<Ts>...> slots;
        const bool all = krys::apply(
          [&](auto &...slot)
          {
            // Missing parts are only allowed for those that are a `Maybe`.
            return parse_property::ConsumeAnyOrder(copy, state, slot...)
                   && ((OptionalLike<Ts> || slot.has_value()) && ...);
          },
          slots);
        if (!all)
        {
          return null;
        }

        tokens = copy;
        return krys::apply([](auto &...slot) { return T {TakeFromSlot<Ts>(slot)...}; }, slots);
      }
    };
  }
}

namespace krys::web::css::traits
{
  template <typename T>
  requires DerivedFromSpecializationOf<T, specified::AllOf>
  struct Shape<T> : specified::detail::PartsShape<T>
  {
  };

  template <typename T>
  requires DerivedFromSpecializationOf<T, specified::AllOf>
  struct Parse<T> : specified::detail::ParseAllOf<T, SpecializationBase<T, specified::AllOf>>
  {
  };

  /// @brief Its parts in the order of the grammar, without those that are missing.
  template <typename T>
  requires TupleLike<T> && DerivedFromSpecializationOf<T, specified::AllOf>
  struct Serialise<T> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
