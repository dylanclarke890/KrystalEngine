#pragma once

#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'flex-shrink'> = <number [0,∞]>
  /// @see https://drafts.csswg.org/css-flexbox-1/#propdef-flex-shrink
  using FlexShrink = Number<NonNegative>;
}
