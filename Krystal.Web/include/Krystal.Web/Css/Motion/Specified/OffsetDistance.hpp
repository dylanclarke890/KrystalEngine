#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'offset-distance'> = <length-percentage>
  // https://drafts.csswg.org/motion-1/#propdef-offset-distance
  using OffsetDistance = LengthPercentage<>;
}
