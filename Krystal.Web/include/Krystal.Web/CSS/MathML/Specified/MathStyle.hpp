#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'math-style'> = normal | compact
  /// @see https://w3c.github.io/mathml-core/#propdef-math-style
  struct MathStyle : OneOf<keywords::Normal, keywords::Compact>
  {
    using OneOf::OneOf;
  };
}
