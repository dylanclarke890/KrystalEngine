#pragma once

#include "Krystal.Core/Concepts.hpp"
#include <cstddef>

namespace krys::web::css::specified::detail
{
  /// @brief The index of the first of @p Ts that is @p T.
  template <typename T, typename... Ts>
  consteval size_t IndexOfPart() noexcept
  {
    constexpr bool matches[] = {SameType<T, Ts>...};
    for (size_t i = 0; i < sizeof...(Ts); ++i)
    {
      if (matches[i])
      {
        return i;
      }
    }
    return sizeof...(Ts);
  }
}
