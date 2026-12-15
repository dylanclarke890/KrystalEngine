#pragma once

#include "Krystal.Web/Css/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  // scaleZ( [ <number> | <percentage> ] )
  struct ScaleZFunction : Function<keywords::ScaleZ, ScaleFactor>
  {
  };
}
