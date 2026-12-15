#pragma once

#include "Krystal.Web/CSS/Images/Specified/ImageOrNone.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'border-image-source'> = none | <image>
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-source
  using BorderImageSource = ImageOrNone;
}
