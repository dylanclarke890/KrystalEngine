#pragma once

#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  // scaleX( [ <number> | <percentage> ] )
  struct ScaleXFunction : Function<keywords::ScaleX, ScaleFactor>
  {
  };
}
