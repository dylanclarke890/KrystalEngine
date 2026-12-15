#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // rotateX( [ <angle> | <zero> ] )
  struct RotateXFunction : Function<keywords::RotateX, Angle<>>
  {
  };
}
