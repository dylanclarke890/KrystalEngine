#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'rx'/'ry'> = <length-percentage [0,∞]> | auto
  // https://svgwg.org/svg2-draft/geometry.html#RX
  // https://svgwg.org/svg2-draft/geometry.html#RY
  using SVGRadiusComponent = LengthPercentageOrAuto<NonNegative>;
}
