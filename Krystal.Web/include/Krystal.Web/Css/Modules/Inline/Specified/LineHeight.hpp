#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'line-height'> = normal | <number [0,∞]> | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-inline/#propdef-line-height
  using LineHeight =
    NumericVariant<keywords::Normal, Number<NonNegative>, LengthPercentage<NonNegativeUnzoomed>>;
}

namespace krys::web::css
{
  // Instantiated in LineHeight.cpp.
  extern template struct SpecifiedType<specified::LineHeight>;
}
