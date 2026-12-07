#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css::specified
{
  /// @brief The horizontal (`Width()`) and vertical (`Height()`) spacing between a table's cells.
  // <'border-spacing'> = <length [0,∞]>{1,2}
  // https://drafts.csswg.org/css-tables-3/#propdef-border-spacing
  using BorderSpacing = MinimallySerialisingSpaceSeparatedSize<Length<NonNegativeUnzoomed>>;
}

namespace krys::web::css
{
  // Instantiated in BorderSpacing.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::BorderSpacing>;
}
