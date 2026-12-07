#pragma once

#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"

namespace krys::web::css
{
  /// @brief The specified value of type @p T that @p value holds, or null if it isn't one.
  template <typename T>
  KRYS_NODISCARD Maybe<T> SpecifiedFrom(const Value &value) noexcept
  {
    const auto *typed = DynamicDowncast<TypedValue<T>>(value);
    return typed ? Maybe<T> {typed->Get()} : null;
  }
}
