#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <opacity-value> = <number> | <percentage>
  // NOTE: A percentage is parsed as the number it equals, so only a calc() is still one.
  // https://drafts.csswg.org/css-color-4/#typedef-opacity-opacity-value
  using OpacityValue = NumericVariant<Number<>, Percentage<>>;
}

namespace krys::web::css
{
  // Instantiated in OpacityValue.cpp.
  extern template struct SpecifiedType<specified::OpacityValue>;
}
