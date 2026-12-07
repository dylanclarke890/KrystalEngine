#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'baseline-shift'> = sub | super | <length-percentage>
  // https://drafts.csswg.org/css-inline-3/#propdef-baseline-shift
  using BaselineShift = PrimitiveNumericOrKeyword<LengthPercentage<>, keywords::Sub, keywords::Super>;
}

namespace krys::web::css
{
  // Instantiated in BaselineShift.cpp.
  extern template struct SpecifiedType<specified::BaselineShift>;
}
