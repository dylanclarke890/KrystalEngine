#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'padding-top'> = <length-percentage [0,∞]>
  /// @see https://drafts.csswg.org/css-box-4/#padding-physical
  using PaddingEdge = LengthPercentage<NonNegative>;
}
