#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'cx'/'cy'> = <length-percentage>
  // https://svgwg.org/svg2-draft/geometry.html#CX
  // https://svgwg.org/svg2-draft/geometry.html#CY
  using SVGCenterCoordinateComponent = LengthPercentage<>;
}
