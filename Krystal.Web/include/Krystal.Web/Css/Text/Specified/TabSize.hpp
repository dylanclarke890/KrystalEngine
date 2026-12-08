#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Range.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumeric.hpp"

namespace krys::web::css::specified
{
  // <'tab-size'> = <number [0,∞]> | <length [0,∞]>
  // https://drafts.csswg.org/css-text-3/#propdef-tab-size
  using TabSize = NumericVariant<Number<NonNegative>, Length<NonNegative>>;
}

namespace krys::web::css
{
  // Instantiated in TabSize.cpp.
  extern template struct SpecifiedType<specified::TabSize>;
}
