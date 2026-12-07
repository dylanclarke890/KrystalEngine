#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'letter-spacing'> = normal | <length-percentage>, and the same for word-spacing.
  // https://drafts.csswg.org/css-text-4/#propdef-letter-spacing
  using TextSpacing = PrimitiveNumericOrKeyword<LengthPercentage<AllUnzoomed>, keywords::Normal>;
}

namespace krys::web::css
{
  // Instantiated in TextSpacing.cpp.
  extern template struct SpecifiedType<specified::TextSpacing>;
}
