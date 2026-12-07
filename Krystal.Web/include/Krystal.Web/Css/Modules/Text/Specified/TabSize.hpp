#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'tab-size'> = <number [0,∞]> | <length [0,∞]>
  // https://drafts.csswg.org/css-text-3/#propdef-tab-size
  using TabSize = NumericVariant<Number<NonNegative, float>, Length<NonNegative>>;
}

namespace krys::web::css
{
  // Instantiated in TabSize.cpp.
  extern template struct SpecifiedType<specified::TabSize>;
}
