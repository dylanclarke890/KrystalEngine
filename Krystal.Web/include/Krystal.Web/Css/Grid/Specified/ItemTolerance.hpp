#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'item-tolerance'> = normal | <length-percentage [0,∞]> | infinite
  // https://drafts.csswg.org/css-grid-3/#item-tolerance
  using ItemTolerance =
    NumericVariant<LengthPercentage<NonNegativeUnzoomed>, keywords::Normal, keywords::Infinite>;
}
