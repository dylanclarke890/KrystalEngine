#pragma once

#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'flex-grow'> = <number [0,∞]>
  /// @see https://drafts.csswg.org/css-flexbox-1/#propdef-flex-grow
  using FlexGrow = Number<NonNegative>;
}
