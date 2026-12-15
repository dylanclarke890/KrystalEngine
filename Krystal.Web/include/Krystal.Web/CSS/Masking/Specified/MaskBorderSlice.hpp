#pragma once

#include "Krystal.Web/CSS/Borders/Specified/BorderImageSlice.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'mask-border-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-slice
  using MaskBorderSlice = BorderImageSlice;
}
