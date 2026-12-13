#pragma once

#include <tuplet/tuple.hpp>

namespace krys
{
  /// @brief A tuple that is an aggregate: brace-initialised, and trivially copyable when its elements are.
  /// @note Its elements are reached with an unqualified `get<I>` (found by argument-dependent lookup) or
  /// `krys::apply`; `std::get` and `std::apply` don't take it.
  template <typename... Ts>
  using AggregateTuple = tuplet::tuple<Ts...>;
}
