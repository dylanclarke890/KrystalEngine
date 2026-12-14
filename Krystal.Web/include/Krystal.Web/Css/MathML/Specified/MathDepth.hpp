#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'math-depth'> = auto-add | add(<integer>) | <integer>
  // https://w3c.github.io/mathml-core/#propdef-math-depth
  struct MathDepth : OneOf<keywords::AutoAdd, Integer<>, FunctionNotation<KeywordId::Add, Integer<>>>
  {
    using OneOf::OneOf;
  };
}
