#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'tab-size'> = <number [0,∞]> | <length [0,∞]>
  // https://drafts.csswg.org/css-text-3/#propdef-tab-size
  using TabSize = NumericVariant<Number<NonNegative>, Length<NonNegative>>;
}
