#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // rotateX( [ <angle> | <zero> ] )
  struct RotateXFunction : Function<keywords::RotateX, Angle<>>
  {
  };
}
