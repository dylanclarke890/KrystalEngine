#pragma once

#include "Krystal.Web/CSS/Images/Specified/ImageOrNone.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'mask-border-source'> = none | <image>
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-source
  // FIXME: Support mask-border-mode, `luminance | alpha`.
  using MaskBorderSource = ImageOrNone;
}
