#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-size`.
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-size
  struct MaskSize : BackgroundSize
  {
    KRYS_NODISCARD bool operator==(const MaskSize &) const noexcept = default;
  };
}
