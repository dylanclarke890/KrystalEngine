#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <compositing-operator> = add | subtract | intersect | exclude
  /// @see https://drafts.csswg.org/css-masking-1/#typedef-compositing-operator
  struct MaskComposite : OneOf<keywords::Add, keywords::Subtract, keywords::Intersect, keywords::Exclude>
  {
    using OneOf::OneOf;
  };
}
