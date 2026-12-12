#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <content-distribution> = space-between | space-around | space-evenly | stretch
  // https://drafts.csswg.org/css-align/#typedef-content-distribution
  using ContentDistribution =
    Variant<keywords::SpaceBetween, keywords::SpaceAround, keywords::SpaceEvenly, keywords::Stretch>;
}
