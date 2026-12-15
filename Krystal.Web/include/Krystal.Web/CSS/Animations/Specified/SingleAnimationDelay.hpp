#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-delay> = <time>
  /// @see https://drafts.csswg.org/css-animations-1/#propdef-animation-delay
  // FIXME: css-animations-2 makes `animation-delay` a shorthand, `[ <'animation-delay-start'>
  // <'animation-delay-end'>? ]#`, of `animation-delay-start` (`<time>#`) and `animation-delay-end`
  // (`<time [0s,∞]>#`).
  using SingleAnimationDelay = Time<>;
}
