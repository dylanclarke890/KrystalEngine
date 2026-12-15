#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <single-transition-delay> = <time>
  // https://drafts.csswg.org/css-transitions-1/#propdef-transition-delay
  using SingleTransitionDelay = Time<>;
}
