#pragma once

#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'max-width'> = none | min-content | max-content | fit-content | stretch | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-sizing-3/#max-size-properties
  // FIXME: Support contain, fit-content() and calc-size().
  using MaximumSize =
    NumericVariant<LengthPercentage<NonNegativeUnzoomed>, keywords::None, keywords::MinContent,
                   keywords::MaxContent, keywords::FitContent, keywords::Stretch>;
}
