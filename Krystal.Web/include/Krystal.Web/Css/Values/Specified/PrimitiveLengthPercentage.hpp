#pragma once

#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Range.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  /// @brief A property's lone `<length-percentage>` in range @p R, as its typed specified value.
  template <auto R = All>
  using PrimitiveLengthPercentage = LengthPercentage<R>;

  /// @brief A property's `auto | <length-percentage>` in range @p R, as its typed specified value.
  template <auto R = All>
  using PrimitiveLengthPercentageOrAuto = PrimitiveNumericOrKeyword<LengthPercentage<R>, keywords::Auto>;
}

namespace krys::web::css
{
  // Instantiated in PrimitiveLengthPercentage.cpp.
  extern template struct SpecifiedType<specified::PrimitiveLengthPercentage<All>>;
  extern template struct SpecifiedType<specified::PrimitiveLengthPercentage<NonNegative>>;
  extern template struct SpecifiedType<specified::PrimitiveLengthPercentage<NonNegativeUnzoomed>>;
  extern template struct SpecifiedType<specified::PrimitiveLengthPercentageOrAuto<AllUnzoomed>>;
  extern template struct SpecifiedType<specified::PrimitiveLengthPercentageOrAuto<NonNegative>>;
}
