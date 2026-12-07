#pragma once

#include "Krystal.Web/Css/Values/Specified/PrimitiveLengthPercentage.hpp"

namespace krys::web::css::specified
{
  // <'margin-top'> = <length-percentage> | auto
  // https://drafts.csswg.org/css-box/#margin-physical
  using MarginEdge = PrimitiveLengthPercentageOrAuto<AllUnzoomed>;
}
