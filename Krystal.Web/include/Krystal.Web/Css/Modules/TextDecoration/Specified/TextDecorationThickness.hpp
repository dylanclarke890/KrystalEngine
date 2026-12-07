#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'text-decoration-thickness'> = auto | from-font | <length-percentage>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-thickness
  using TextDecorationThickness =
    PrimitiveNumericOrKeyword<LengthPercentage<AllUnzoomed>, keywords::Auto, keywords::FromFont>;
}

namespace krys::web::css
{
  // Instantiated in TextDecorationThickness.cpp.
  extern template struct SpecifiedType<specified::TextDecorationThickness>;
}
