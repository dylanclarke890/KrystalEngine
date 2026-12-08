#pragma once

#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"

namespace krys::web::css
{
  /// @brief Whether properties take comma-separated lists of @p T that are read an item at a time, such as
  /// the layers of `background-image`. Their specified type is `CommaSeparatedList<T>`.
  template <typename T>
  constexpr inline bool IsListItem = false;

  namespace detail
  {
    template <typename T>
    constexpr inline bool IsItemList = false;

    template <typename T>
    constexpr inline bool IsItemList<CommaSeparatedList<T>> = IsListItem<T>;
  }
}
