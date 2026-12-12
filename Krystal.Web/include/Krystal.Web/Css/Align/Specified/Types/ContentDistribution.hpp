#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <content-distribution> = space-between | space-around | space-evenly | stretch
  // https://drafts.csswg.org/css-align/#typedef-content-distribution
  using ContentDistribution =
    OneOf<keywords::SpaceBetween, keywords::SpaceAround, keywords::SpaceEvenly, keywords::Stretch>;
}
