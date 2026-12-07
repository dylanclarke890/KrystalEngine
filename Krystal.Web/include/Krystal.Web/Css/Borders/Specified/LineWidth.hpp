#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Range.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <line-width> = <length [0,∞]> | thin | medium | thick
  // https://drafts.csswg.org/css-backgrounds/#typedef-line-width
  using LineWidth =
    PrimitiveNumericOrKeyword<Length<NonNegative>, keywords::Thin, keywords::Medium, keywords::Thick>;
}

namespace krys::web::css
{
  // Instantiated in LineWidth.cpp.
  extern template struct SpecifiedType<specified::LineWidth>;
}
