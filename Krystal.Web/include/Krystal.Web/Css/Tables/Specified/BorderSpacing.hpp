#pragma once

#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief The horizontal (`Width()`) and vertical (`Height()`) spacing between a table's cells.
  // <'border-spacing'> = <length [0,∞]>{1,2}
  // https://drafts.csswg.org/css-tables-3/#propdef-border-spacing
  using BorderSpacing = SpaceSeparated<Coalescing<WidthAndHeight<Length<NonNegativeUnzoomed>>>>;
}
