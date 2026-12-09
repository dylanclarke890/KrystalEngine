#pragma once

#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'perspective'> = none | <length [0,∞]>
  // https://drafts.csswg.org/css-transforms-2/#propdef-perspective
  using Perspective = LengthOrNone;
}
