#pragma once

#include "Krystal.Web/Css/Borders/Specified/BorderImageSlice.hpp"

namespace krys::web::css::specified
{
  // <'mask-border-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border-slice
  using MaskBorderSlice = BorderImageSlice;
}
