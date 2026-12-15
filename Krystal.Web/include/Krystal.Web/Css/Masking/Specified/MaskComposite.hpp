#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <compositing-operator> = add | subtract | intersect | exclude
  /// @see https://drafts.csswg.org/css-masking-1/#typedef-compositing-operator
  struct MaskComposite : OneOf<keywords::Add, keywords::Subtract, keywords::Intersect, keywords::Exclude>
  {
    using OneOf::OneOf;
  };
}
