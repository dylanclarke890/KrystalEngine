#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'padding-top'> = <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-box-4/#padding-physical
  using PaddingEdge = LengthPercentage<NonNegative>;
}
