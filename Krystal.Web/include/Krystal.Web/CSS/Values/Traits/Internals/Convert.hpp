#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"

namespace krys::web::css::detail
{
  /// @brief @p value as a @p T, which @p TConversion converts to unless it's one already. Conversions that
  /// don't need the context don't take it.
  template <template <typename> typename TConversion, typename T, typename TValue, typename... TContext>
  KRYS_NODISCARD T Convert(const TValue &value, TContext &...context) noexcept
  {
    if constexpr (SameType<T, TValue>)
    {
      return value;
    }
    else
    {
      static_assert(sizeof(TConversion<T>), "The header with its conversion is missing");
      if constexpr (requires { TConversion<T> {}(value, context...); })
      {
        return TConversion<T> {}(value, context...);
      }
      else
      {
        return TConversion<T> {}(value);
      }
    }
  }
}
