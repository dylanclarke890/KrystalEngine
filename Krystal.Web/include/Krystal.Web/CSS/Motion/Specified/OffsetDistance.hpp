#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'offset-distance'> = <length-percentage>
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-distance
  using OffsetDistance = LengthPercentage<>;
}
