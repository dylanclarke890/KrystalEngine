#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/Convert.hpp"
#include "Krystal.Web/CSS/Values/Traits/NoConversionDataRequiredTag.hpp"

namespace krys::web::css
{
  class ComputationContext;
  class ToLengthConversionData;

  namespace traits
  {
    /// @brief Converts a specified value to the computed type @p T. Types with parts convert part by part,
    /// from a value with the same structure. Other types specialise it:
    ///
    /// template <>
    /// struct ToComputed<computed::X>
    /// {
    ///   computed::X operator()(const specified::X &, const css::ComputationContext &) noexcept;
    /// };
    ///
    /// The state is left out if it isn't needed.
    template <typename T>
    struct ToComputed;
  }

  /// @brief The @p T that the specified @p value computes to.
  /// @param context The `ComputationContext`; where there isn't one, a `ToLengthConversionData`, or a
  /// `NoConversionDataRequiredTag` for values that don't depend on anything.
  // The context is for every member, so it's never forwarded.
  // NOLINTBEGIN(cppcoreguidelines-missing-std-forward)
  template <typename T, typename TValue, typename... TContext>
  KRYS_NODISCARD T ToComputed(const TValue &value, TContext &&...context) noexcept
  {
    return detail::Convert<traits::ToComputed, T>(value, context...);
  }

  // NOLINTEND(cppcoreguidelines-missing-std-forward)
}
