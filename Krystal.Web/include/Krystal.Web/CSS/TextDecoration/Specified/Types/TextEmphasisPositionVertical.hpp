#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ over | under ]
  struct TextEmphasisPositionVertical : OneOf<keywords::Over, keywords::Under>
  {
    using OneOf::OneOf;
  };
}
