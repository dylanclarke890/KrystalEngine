#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'row-gap'> = normal | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-align/#column-row-gap
  using GapGutter = NumericVariant<LengthPercentage<NonNegative>, keywords::Normal>;
}
