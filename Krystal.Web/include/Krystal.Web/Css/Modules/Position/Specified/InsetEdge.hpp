#pragma once

#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'top'> = auto | <length-percentage>
  // https://drafts.csswg.org/css-position-3/#propdef-top
  using InsetEdge = PrimitiveNumericOrKeyword<LengthPercentage<AllUnzoomed>, keywords::Auto>;
}

namespace krys::web::css
{
  // Instantiated in InsetEdge.cpp.
  extern template class TypedValue<specified::InsetEdge>;
}
