#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-transition-delay> = <time>
  /// @see https://drafts.csswg.org/css-transitions-1/#propdef-transition-delay
  using SingleTransitionDelay = Time<>;
}
