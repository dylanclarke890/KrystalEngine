#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'letter-spacing'> = normal | <length-percentage>, and the same for word-spacing.
  // https://drafts.csswg.org/css-text-4/#propdef-letter-spacing
  using TextSpacing = NumericVariant<LengthPercentage<AllUnzoomed>, keywords::Normal>;
}
