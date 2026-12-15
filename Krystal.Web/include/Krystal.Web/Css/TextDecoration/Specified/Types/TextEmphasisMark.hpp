#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ dot | circle | double-circle | triangle | sesame ]
  struct TextEmphasisMark
      : OneOf<keywords::Dot, keywords::Circle, keywords::DoubleCircle, keywords::Triangle, keywords::Sesame>
  {
    using OneOf::OneOf;
  };
}
