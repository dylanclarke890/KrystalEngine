#pragma once

#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"

namespace krys::web::css::specified
{
  // <'top'> = auto | <length-percentage>
  // https://drafts.csswg.org/css-position-3/#propdef-top
  using InsetEdge = PrimitiveLengthPercentageOrAuto<AllUnzoomed>;
}
