#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ right | left ]
  struct TextEmphasisPositionSide : OneOf<keywords::Right, keywords::Left>
  {
    using OneOf::OneOf;
  };
}
