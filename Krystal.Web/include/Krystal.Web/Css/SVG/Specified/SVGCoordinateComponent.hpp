#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'x'/'y'> = <length-percentage>
  // https://svgwg.org/svg2-draft/geometry.html#X
  // https://svgwg.org/svg2-draft/geometry.html#Y
  using SVGCoordinateComponent = LengthPercentage<>;
}
