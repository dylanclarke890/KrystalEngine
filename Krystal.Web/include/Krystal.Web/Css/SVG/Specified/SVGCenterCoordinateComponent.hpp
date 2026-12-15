#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'cx'/'cy'> = <length-percentage>
  /// @see https://svgwg.org/svg2-draft/geometry.html#CX
  /// @see https://svgwg.org/svg2-draft/geometry.html#CY
  using SVGCenterCoordinateComponent = LengthPercentage<>;
}
