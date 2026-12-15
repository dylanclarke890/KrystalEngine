#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'orphans'> = <integer [1,∞]>
  // https://drafts.csswg.org/css-break-4/#propdef-orphans
  using Orphans = Integer<Positive>;
}
