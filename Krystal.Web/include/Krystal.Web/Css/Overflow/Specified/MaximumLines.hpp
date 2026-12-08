#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'max-lines'> = none | <integer [1,∞]>
  // https://drafts.csswg.org/css-overflow-4/#propdef-max-lines
  using MaximumLines = NumericVariant<Integer<Positive>, keywords::None>;
}
