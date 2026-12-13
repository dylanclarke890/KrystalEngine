#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/Convert.hpp"

namespace krys::web::css
{
  class ComputedStyle;

  namespace traits
  {
    /// @brief Converts a computed value back to the specified type @p T, as `ToComputed` does the other way,
    /// with the `ComputedStyle` the value is from.
    template <typename T>
    struct ToSpecified;
  }

  /// @brief The specified @p T for the computed @p value.
  // The context is for every member, so it's never forwarded.
  // NOLINTBEGIN(cppcoreguidelines-missing-std-forward)
  template <typename T, typename TValue, typename... TContext>
  KRYS_NODISCARD T ToSpecified(const TValue &value, TContext &&...context) noexcept
  {
    return detail::Convert<traits::ToSpecified, T>(value, context...);
  }

  // NOLINTEND(cppcoreguidelines-missing-std-forward)
}
