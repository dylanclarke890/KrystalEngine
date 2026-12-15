#pragma once

#include "Krystal.Web/CSS/Borders/Specified/BorderImageRepeat.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'mask-border-repeat'> = [ stretch | repeat | round | space ]{1,2}
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-repeat
  using MaskBorderRepeat = BorderImageRepeat;
}
