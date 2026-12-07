#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'max-lines'> = none | <integer [1,∞]>
  // https://drafts.csswg.org/css-overflow-4/#propdef-max-lines
  using MaximumLines = PrimitiveNumericOrKeyword<Integer<Positive>, keywords::None>;
}

namespace krys::web::css
{
  // Instantiated in MaximumLines.cpp.
  extern template struct SpecifiedType<specified::MaximumLines>;
}
