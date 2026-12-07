#pragma once

#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"

namespace krys::web::css::specified
{
  /// @brief A property's lone `<length-percentage>` in range @p R, as its typed specified value.
  template <auto R = All>
  using PrimitiveLengthPercentage = LengthPercentage<R>;
}

namespace krys::web::css
{
  // Instantiated in PrimitiveLengthPercentage.cpp.
  extern template class TypedValue<specified::PrimitiveLengthPercentage<All>>;
  extern template class TypedValue<specified::PrimitiveLengthPercentage<NonNegative>>;
  extern template class TypedValue<specified::PrimitiveLengthPercentage<NonNegativeUnzoomed>>;
}
