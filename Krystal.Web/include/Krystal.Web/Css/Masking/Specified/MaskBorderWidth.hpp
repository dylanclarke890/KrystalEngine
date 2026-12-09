#pragma once

#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"

namespace krys::web::css::specified
{
  // <'mask-border-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border-width
  using MaskBorderWidth = BorderImageWidth;
}
