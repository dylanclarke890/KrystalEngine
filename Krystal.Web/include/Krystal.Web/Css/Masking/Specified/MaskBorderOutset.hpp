#pragma once

#include "Krystal.Web/Css/Borders/Specified/BorderImageOutset.hpp"

namespace krys::web::css::specified
{
  // <'mask-border-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border-outset
  using MaskBorderOutset = BorderImageOutset;
}
