#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css
{
  // <ray-size> = closest-side | closest-corner | farthest-side | farthest-corner | sides
  // https://drafts.csswg.org/motion-1/#typedef-ray-size
  using RaySize = Variant<keywords::ClosestCorner, keywords::ClosestSide, keywords::FarthestCorner,
                          keywords::FarthestSide, keywords::Sides>;
}
