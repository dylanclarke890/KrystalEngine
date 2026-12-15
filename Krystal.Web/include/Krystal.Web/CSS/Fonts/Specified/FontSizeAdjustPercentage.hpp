#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'size-adjust'> = <percentage [0,∞]>
  /// @see https://drafts.csswg.org/css-fonts-5/#descdef-font-face-size-adjust
  using FontSizeAdjustPercentage = Percentage<NonNegative>;
}
