#pragma once

#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'r'> = <length-percentage [0,∞]>
  /// @see https://svgwg.org/svg2-draft/geometry.html#R
  using SVGRadius = LengthPercentage<NonNegative>;
}
