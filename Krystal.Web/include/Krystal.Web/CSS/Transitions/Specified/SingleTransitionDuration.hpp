#pragma once

#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-transition-duration> = <time [0,∞]>
  /// @see https://drafts.csswg.org/css-transitions-1/#propdef-transition-duration
  using SingleTransitionDuration = Time<NonNegative>;
}
