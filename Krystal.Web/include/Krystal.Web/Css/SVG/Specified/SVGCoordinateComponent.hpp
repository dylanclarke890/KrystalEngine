#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'x'/'y'> = <length-percentage>
  /// @see https://svgwg.org/svg2-draft/geometry.html#X
  /// @see https://svgwg.org/svg2-draft/geometry.html#Y
  using SVGCoordinateComponent = LengthPercentage<>;
}
