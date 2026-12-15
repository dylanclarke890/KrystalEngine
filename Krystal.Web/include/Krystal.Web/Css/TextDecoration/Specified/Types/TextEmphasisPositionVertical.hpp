#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ over | under ]
  struct TextEmphasisPositionVertical : OneOf<keywords::Over, keywords::Under>
  {
    using OneOf::OneOf;
  };
}
