#pragma once

#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'block-step-size'> = none | <length [0,∞]>
  // https://www.w3.org/TR/css-rhythm-1/#propdef-block-step-size
  using BlockStepSize = LengthOrNone;
}
