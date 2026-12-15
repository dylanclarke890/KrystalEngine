#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <single-transition-duration> = <time [0,∞]>
  // https://drafts.csswg.org/css-transitions-1/#propdef-transition-duration
  using SingleTransitionDuration = Time<NonNegative>;
}
