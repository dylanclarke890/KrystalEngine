#pragma once

#include "Krystal.Web/Css/Values/Generic/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief The horizontal (`Width()`) and vertical (`Height()`) spacing between a table's cells.
  // <'border-spacing'> = <length [0,∞]>{1,2}
  // https://drafts.csswg.org/css-tables-3/#propdef-border-spacing
  using BorderSpacing = SpaceSeparated<Coalescing<WidthAndHeight<Length<NonNegativeUnzoomed>>>>;
}

namespace krys::web::css
{
  // Instantiated in BorderSpacing.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderSpacing>;
}
