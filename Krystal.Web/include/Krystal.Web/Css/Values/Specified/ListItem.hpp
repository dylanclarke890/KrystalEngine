#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css
{
  /// @brief Whether properties take comma-separated lists of @p T that are read an item at a time, such as
  /// the layers of `background-image`. Their specified type is `CommaSeparated<SmallList<T, 0>>`.
  template <typename T>
  constexpr inline bool IsListItem = false;

  namespace detail
  {
    template <typename T>
    constexpr inline bool IsItemList = false;

    template <typename T>
    constexpr inline bool IsItemList<CommaSeparated<SmallList<T, 0>>> = IsListItem<T>;
  }
}
