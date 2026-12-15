#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'r'> = <length-percentage [0,∞]>
  // https://svgwg.org/svg2-draft/geometry.html#R
  using SVGRadius = LengthPercentage<NonNegative>;
}
