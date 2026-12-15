#pragma once

#include "Krystal.Web/Css/Images/Specified/ImageOrNone.hpp"

namespace krys::web::css::specified
{
  // <'mask-border-source'> = none | <image>
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border-source
  // FIXME: Support mask-border-mode, `luminance | alpha`.
  using MaskBorderSource = ImageOrNone;
}
