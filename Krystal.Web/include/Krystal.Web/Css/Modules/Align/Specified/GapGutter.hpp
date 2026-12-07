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
  // <'row-gap'> = normal | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-align/#column-row-gap
  using GapGutter = PrimitiveNumericOrKeyword<LengthPercentage<NonNegative>, keywords::Normal>;
}

namespace krys::web::css
{
  // Instantiated in GapGutter.cpp.
  extern template struct SpecifiedType<specified::GapGutter>;
}
