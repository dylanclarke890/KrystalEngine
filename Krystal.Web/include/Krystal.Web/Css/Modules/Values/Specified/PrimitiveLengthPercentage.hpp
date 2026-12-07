#pragma once

#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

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
