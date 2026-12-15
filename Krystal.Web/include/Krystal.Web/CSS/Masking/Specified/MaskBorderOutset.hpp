#pragma once

#include "Krystal.Web/CSS/Borders/Specified/BorderImageOutset.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'mask-border-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-outset
  using MaskBorderOutset = BorderImageOutset;
}
