#pragma once

#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"

namespace krys::web::css::specified
{
  // <'margin-top'> = <length-percentage> | auto
  // https://drafts.csswg.org/css-box/#margin-physical
  using MarginEdge = PrimitiveLengthPercentageOrAuto<AllUnzoomed>;
}
