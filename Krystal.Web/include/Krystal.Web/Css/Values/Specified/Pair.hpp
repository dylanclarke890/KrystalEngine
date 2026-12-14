#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"

namespace krys::web::css::specified
{
  /// @brief Two values, a @p T and then a @p U: `<t> <u>`, or `<t>{2}` when they're the same. It parses and
  /// serialises as a `Sequence`, with a space between them; the modifiers around it change that:
  /// `CommaSeparated<Pair<T, U>>` is `<t>, <u>`, and `SpaceSeparated<Coalescing<Pair<T>>>` is `<t>{1,2}`,
  /// whose second is left out when it repeats the first. A value made of it is a strong type derived from it:
  /// `struct X : Pair<...> { using Pair::Pair; };`.
  template <typename T, typename U = T>
  struct Pair : Sequence<T, U>
  {
    constexpr Pair(T first, U second) noexcept : Sequence<T, U>(krys::move(first), krys::move(second))
    {
    }

    KRYS_NODISCARD constexpr const T &First() const noexcept
    {
      return this->template Get<0>();
    }

    KRYS_NODISCARD constexpr const U &Second() const noexcept
    {
      return this->template Get<1>();
    }

    KRYS_NODISCARD bool operator==(const Pair &) const noexcept = default;
  };
}
