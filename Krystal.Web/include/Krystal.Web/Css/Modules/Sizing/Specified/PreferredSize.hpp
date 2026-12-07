#pragma once

#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'width'> = auto | min-content | max-content | fit-content | stretch | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-sizing-3/#preferred-size-properties
  /// @brief The preferred sizes and the minimum ones, which take the same values.
  // FIXME: Support contain, fit-content() and calc-size().
  using PreferredSize =
    PrimitiveNumericOrKeyword<LengthPercentage<NonNegativeUnzoomed>, keywords::Auto, keywords::MinContent,
                              keywords::MaxContent, keywords::FitContent, keywords::Stretch>;
}

namespace krys::web::css
{
  // Instantiated in PreferredSize.cpp.
  extern template struct SpecifiedType<specified::PreferredSize>;
}
