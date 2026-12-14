#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-size`. Unlike `background-size`, it leaves a lone length as it is.
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-size
  struct MaskSize : BackgroundSize
  {
    KRYS_NODISCARD bool operator==(const MaskSize &) const noexcept = default;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskSize> = true;
}
