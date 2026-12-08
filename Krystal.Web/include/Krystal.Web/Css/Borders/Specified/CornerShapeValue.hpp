#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/Range.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // superellipse(<number [0,∞]> | infinity)
  using SuperellipseFunction =
    FunctionNotation<ValueId::Superellipse, NumericVariant<Number<NonNegative>, keywords::Infinity>>;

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
