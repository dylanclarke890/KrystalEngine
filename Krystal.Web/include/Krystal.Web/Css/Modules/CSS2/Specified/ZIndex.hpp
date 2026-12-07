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
  // <'z-index'> = auto | <integer>
  // https://drafts.csswg.org/css2/#propdef-z-index
  using ZIndex = PrimitiveNumericOrKeyword<Integer<>, keywords::Auto>;
}

namespace krys::web::css
{
  // Instantiated in ZIndex.cpp.
  extern template struct SpecifiedType<specified::ZIndex>;
}
