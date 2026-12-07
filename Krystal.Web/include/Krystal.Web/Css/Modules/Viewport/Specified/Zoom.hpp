#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'zoom'> = <percentage [0,∞]> | <number [0,∞]>
  // https://drafts.csswg.org/css-viewport/#propdef-zoom
  using Zoom = NumericVariant<Percentage<NonNegative, float>, Number<NonNegative, float>>;
}

namespace krys::web::css
{
  // Instantiated in Zoom.cpp.
  extern template struct SpecifiedType<specified::Zoom>;
}
