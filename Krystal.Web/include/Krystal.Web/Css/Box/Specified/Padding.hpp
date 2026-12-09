#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'padding-*'> = <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-box/#padding-physical
  using PaddingEdge = LengthPercentage<NonNegativeUnzoomed>;
}
