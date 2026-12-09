#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css
{
  // <radial-extent> = closest-corner | closest-side | farthest-corner | farthest-side
  // https://drafts.csswg.org/css-images-3/#typedef-radial-extent
  using RadialExtent =
    Variant<keywords::ClosestCorner, keywords::ClosestSide, keywords::FarthestCorner, keywords::FarthestSide>;
}
