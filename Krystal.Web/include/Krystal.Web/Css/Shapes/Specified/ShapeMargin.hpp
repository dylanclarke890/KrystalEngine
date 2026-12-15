#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'shape-margin'> = <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-shapes-1/#propdef-shape-margin
  using ShapeMargin = LengthPercentage<NonNegative>;
}
