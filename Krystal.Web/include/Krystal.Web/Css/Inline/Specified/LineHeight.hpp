#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'line-height'> = normal | <number [0,∞]> | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-inline/#propdef-line-height
  using LineHeight =
    NumericVariant<keywords::Normal, Number<NonNegative>, LengthPercentage<NonNegativeUnzoomed>>;
}
