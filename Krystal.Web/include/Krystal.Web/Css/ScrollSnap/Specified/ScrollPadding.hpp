#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'scroll-padding-*'> = auto | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-scroll-snap-1/#padding-longhands-physical
  using ScrollPaddingEdge = LengthPercentageOrAuto<NonNegative>;
}
