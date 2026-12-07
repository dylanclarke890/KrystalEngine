#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'max-width'> = none | min-content | max-content | fit-content | stretch | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-sizing-3/#max-size-properties
  // FIXME: Support contain, fit-content() and calc-size().
  using MaximumSize =
    PrimitiveNumericOrKeyword<LengthPercentage<NonNegativeUnzoomed>, keywords::None, keywords::MinContent,
                              keywords::MaxContent, keywords::FitContent, keywords::Stretch>;
}

namespace krys::web::css
{
  // Instantiated in MaximumSize.cpp.
  extern template struct SpecifiedType<specified::MaximumSize>;
}
