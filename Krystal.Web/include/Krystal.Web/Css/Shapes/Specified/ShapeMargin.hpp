#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'shape-margin'> = <length-percentage [0,∞]>
  // https://www.w3.org/TR/css-shapes/#propdef-shape-margin
  using ShapeMargin = LengthPercentage<NonNegative>;
}
