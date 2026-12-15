#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ right | left ]
  struct TextEmphasisPositionSide : OneOf<keywords::Right, keywords::Left>
  {
    using OneOf::OneOf;
  };
}
