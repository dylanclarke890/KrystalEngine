#pragma once

#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <single-transition-delay> = <time>
  // https://www.w3.org/TR/css-transitions-1/#propdef-transition-delay
  using SingleTransitionDelay = Time<>;
}
