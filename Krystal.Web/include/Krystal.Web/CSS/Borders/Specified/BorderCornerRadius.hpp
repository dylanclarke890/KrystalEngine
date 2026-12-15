#pragma once

#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief A corner's radii: horizontal, then vertical.
  /// @grammar <border-radius> = <slash-separated-border-radius-syntax> | <legacy-border-radius-syntax>
  /// @grammar <legacy-border-radius-syntax> = <length-percentage [0,∞]>{1,2}
  /// @see https://drafts.csswg.org/css-borders-4/#typedef-border-radius
  // FIXME: Take <slash-separated-border-radius-syntax>, <length-percentage [0,∞]> [ / <length-percentage
  // [0,∞]> ]?.
  using BorderCornerRadius = SpaceSeparated<Coalescing<WidthAndHeight<LengthPercentage<NonNegative>>>>;
}
