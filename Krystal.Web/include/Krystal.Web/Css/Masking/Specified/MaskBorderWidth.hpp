#pragma once

#include "Krystal.Web/Css/Borders/Specified/BorderImageWidth.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'mask-border-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-width
  using MaskBorderWidth = BorderImageWidth;
}
