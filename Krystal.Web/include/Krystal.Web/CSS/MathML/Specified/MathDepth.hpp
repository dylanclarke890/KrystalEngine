#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'math-depth'> = auto-add | add(<integer>) | <integer>
  /// @see https://w3c.github.io/mathml-core/#propdef-math-depth
  struct MathDepth : OneOf<keywords::AutoAdd, Integer<>, Function<keywords::Add, Integer<>>>
  {
    using OneOf::OneOf;
  };
}
