#pragma once

#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'widows'> = <integer [1,∞]>
  // https://drafts.csswg.org/css-break-3/#propdef-widows
  using Widows = Integer<Positive>;
}
