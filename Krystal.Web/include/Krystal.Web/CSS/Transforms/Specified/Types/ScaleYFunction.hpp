#pragma once

#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  // scaleY( [ <number> | <percentage> ] )
  struct ScaleYFunction : Function<keywords::ScaleY, ScaleFactor>
  {
  };
}
