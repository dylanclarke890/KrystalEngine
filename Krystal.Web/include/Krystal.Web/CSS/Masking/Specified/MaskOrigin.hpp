#pragma once

#include "Krystal.Web/CSS/Box/Specified/Types/VisualBox.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-origin`.
  // FIXME: Support the other boxes of <coord-box>.
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-origin
  using MaskOrigin = VisualBox;
}
