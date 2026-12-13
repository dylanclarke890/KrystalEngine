#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'math-shift'> = normal | compact
  // https://w3c.github.io/mathml-core/#propdef-math-shift
  struct MathShift : OneOf<keywords::Normal, keywords::Compact>
  {
    using OneOf::OneOf;
  };
}
