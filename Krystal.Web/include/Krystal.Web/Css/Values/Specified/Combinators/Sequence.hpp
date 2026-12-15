#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Parts.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/TupleLike.hpp"
#include <cstddef>

namespace krys::web::css::specified
{
  /// @brief All of @p Ts, in order: a juxtaposition in a grammar, such as `[ first | last ]? baseline`. A
  /// part that is a `Maybe` is a `?`, and can be missing. A value made of it is a strong type derived from
  /// it: `struct X : Sequence<...> { using Sequence::Sequence; };`.
  /// @see https://drafts.csswg.org/css-values-4/#component-combinators
  template <typename... Ts>
  struct Sequence
  {
    static_assert(sizeof...(Ts) >= 2uz, "A sequence has at least two parts.");

    AggregateTuple<Ts...> Parts;

    constexpr Sequence(Ts... parts) noexcept : Parts {krys::move(parts)...}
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

    KRYS_NODISCARD bool operator==(const Sequence &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <typename T>
  requires DerivedFromSpecializationOf<T, specified::Sequence>
  struct Shape<T> : specified::detail::PartsShape<T>
  {
  };

  /// @brief Its parts in order, those that are a `Maybe` only if they're there.
  template <typename T>
  requires DerivedFromSpecializationOf<T, specified::Sequence>
  struct Parse<T> : ParseParts<T>
  {
  };

  /// @brief Its parts in order, without those that are missing.
  template <typename T>
  requires TupleLike<T> && DerivedFromSpecializationOf<T, specified::Sequence>
  struct Serialise<T> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}
