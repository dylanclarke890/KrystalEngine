#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // superellipse(<number [0,∞]> | infinity)
  using SuperellipseFunction =
    FunctionNotation<ValueId::Superellipse,
                     PrimitiveNumericOrKeyword<Number<NonNegative>, keywords::Infinity>>;

  // <corner-shape-value> = round | scoop | bevel | notch | straight | squircle | <superellipse()>
  // https://drafts.csswg.org/css-borders-4/#typedef-corner-shape-value
  using CornerShapeValue = Variant<keywords::Round, keywords::Scoop, keywords::Bevel, keywords::Notch,
                                   keywords::Straight, keywords::Squircle, SuperellipseFunction>;
}

namespace krys::web::css
{
  // Instantiated in CornerShapeValue.cpp.
  extern template struct SpecifiedType<specified::CornerShapeValue>;
}
