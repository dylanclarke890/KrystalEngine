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
  // <'math-depth'> = auto-add | add(<integer>) | <integer>
  // https://w3c.github.io/mathml-core/#propdef-math-depth
  using MathDepth = Variant<keywords::AutoAdd, Integer<>, FunctionNotation<ValueId::Add, Integer<>>>;
}

namespace krys::web::css
{
  // Instantiated in MathDepth.cpp.
  extern template struct SpecifiedType<specified::MathDepth>;
}
