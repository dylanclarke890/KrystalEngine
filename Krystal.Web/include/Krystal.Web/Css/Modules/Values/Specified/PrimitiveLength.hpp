#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  /// @brief A property's lone `<length>` in range @p R, as its typed specified value.
  template <Range R = All>
  using PrimitiveLength = Length<R>;

  /// @brief A property's `<length>` in range @p R or the keyword @p K, as its typed specified value.
  template <Range R, PrimitiveKeyword K>
  using PrimitiveLengthOrKeyword = PrimitiveNumericOrKeyword<Length<R>, K>;
}

namespace krys::web::css
{
  // Instantiated in PrimitiveLength.cpp.
  extern template struct SpecifiedType<specified::PrimitiveLength<All>>;
  extern template struct SpecifiedType<specified::PrimitiveLength<NonNegative>>;
  extern template struct SpecifiedType<specified::PrimitiveLengthOrKeyword<NonNegative, keywords::Auto>>;
  extern template struct SpecifiedType<specified::PrimitiveLengthOrKeyword<NonNegative, keywords::None>>;
}
