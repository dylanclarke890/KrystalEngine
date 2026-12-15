#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'size-adjust'> = <percentage [0,∞]>
  // https://drafts.csswg.org/css-fonts-5/#descdef-font-face-size-adjust
  using FontSizeAdjustPercentage = Percentage<NonNegative>;
}
