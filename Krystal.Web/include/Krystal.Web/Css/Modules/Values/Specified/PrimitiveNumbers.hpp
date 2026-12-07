#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  /// @brief `<'flex-grow'>`, `<'flex-shrink'>` and `<'stroke-miterlimit'>`: `<number [0,∞]>`.
  using NonNegativeNumber = Number<NonNegative, float>;

  /// @brief `<'column-count'>`: `auto | <integer [1,∞]>`. `orphans` and `widows` don't take `auto`.
  using CountOrAuto = PrimitiveNumericOrKeyword<Integer<Positive, uint16>, keywords::Auto>;
}

namespace krys::web::css
{
  /// @brief Whether a property's value can be a lone @p T, so its conversion reads a `TypedValue<T>`.
  template <typename T>
  constexpr bool IsLonePropertyValue = false;

  template <>
  constexpr bool IsLonePropertyValue<specified::Number<>> = true;

  template <>
  constexpr bool IsLonePropertyValue<specified::Number<NonNegative, float>> = true;

  template <>
  constexpr bool IsLonePropertyValue<specified::Integer<>> = true;

  template <>
  constexpr bool IsLonePropertyValue<specified::Time<>> = true;

  template <>
  constexpr bool IsLonePropertyValue<specified::Time<NonNegative>> = true;

  template <>
  constexpr inline bool IsListItem<specified::Time<>> = true;

  template <>
  constexpr inline bool IsListItem<specified::Time<NonNegative>> = true;

  // Instantiated in PrimitiveNumbers.cpp.
  extern template class TypedValue<specified::Number<>>;
  extern template class TypedValue<specified::Number<NonNegative, float>>;
  extern template class TypedValue<specified::Integer<>>;
  extern template class TypedValue<specified::Time<>>;
  extern template class TypedValue<CommaSeparatedList<specified::Time<>>>;
  extern template class TypedValue<specified::Time<NonNegative>>;
  extern template class TypedValue<CommaSeparatedList<specified::Time<NonNegative>>>;
  extern template class TypedValue<specified::CountOrAuto>;
}
