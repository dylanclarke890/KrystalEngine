#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ dot | circle | double-circle | triangle | sesame ]
  struct TextEmphasisMark
      : OneOf<keywords::Dot, keywords::Circle, keywords::DoubleCircle, keywords::Triangle, keywords::Sesame>
  {
    using OneOf::OneOf;
  };
}
