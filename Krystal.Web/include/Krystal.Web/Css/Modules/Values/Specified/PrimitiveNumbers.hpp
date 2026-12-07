#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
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
  template <>
  constexpr inline bool IsListItem<specified::Time<>> = true;

  template <>
  constexpr inline bool IsListItem<specified::Time<NonNegative>> = true;

  // Instantiated in PrimitiveNumbers.cpp.
  extern template struct SpecifiedType<specified::Number<>>;
  extern template struct SpecifiedType<specified::Number<NonNegative, float>>;
  extern template struct SpecifiedType<specified::Integer<>>;
  extern template struct SpecifiedType<specified::Time<>>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::Time<>>>;
  extern template struct SpecifiedType<specified::Time<NonNegative>>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::Time<NonNegative>>>;
  extern template struct SpecifiedType<specified::CountOrAuto>;
}
