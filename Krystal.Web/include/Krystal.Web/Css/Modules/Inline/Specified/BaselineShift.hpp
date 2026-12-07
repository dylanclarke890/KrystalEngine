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
  // <'baseline-shift'> = baseline | sub | super | <length-percentage>
  // https://drafts.csswg.org/css-inline-3/#propdef-baseline-shift
  using BaselineShift =
    PrimitiveNumericOrKeyword<LengthPercentage<>, keywords::Baseline, keywords::Sub, keywords::Super>;
}

namespace krys::web::css
{
  // Instantiated in BaselineShift.cpp.
  extern template struct SpecifiedType<specified::BaselineShift>;
}
