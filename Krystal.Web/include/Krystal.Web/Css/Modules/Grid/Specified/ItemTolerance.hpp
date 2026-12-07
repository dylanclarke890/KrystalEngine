#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'item-tolerance'> = normal | <length-percentage [0,∞]> | infinite
  // https://drafts.csswg.org/css-grid-3/#item-tolerance
  using ItemTolerance =
    PrimitiveNumericOrKeyword<LengthPercentage<NonNegativeUnzoomed>, keywords::Normal, keywords::Infinite>;
}

namespace krys::web::css
{
  // Instantiated in ItemTolerance.cpp.
  extern template struct SpecifiedType<specified::ItemTolerance>;
}
