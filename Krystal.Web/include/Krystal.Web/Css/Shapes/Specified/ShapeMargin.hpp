#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'shape-margin'> = <length-percentage [0,∞]>
  /// @see https://drafts.csswg.org/css-shapes-1/#propdef-shape-margin
  using ShapeMargin = LengthPercentage<NonNegative>;
}
