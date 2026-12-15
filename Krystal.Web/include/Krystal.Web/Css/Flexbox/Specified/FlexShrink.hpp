#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'flex-shrink'> = <number [0,∞]>
  // https://drafts.csswg.org/css-flexbox-1/#propdef-flex-shrink
  using FlexShrink = Number<NonNegative>;
}
