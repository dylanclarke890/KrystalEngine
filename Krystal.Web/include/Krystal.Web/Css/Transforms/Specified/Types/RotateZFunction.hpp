#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // rotateZ( [ <angle> | <zero> ] )
  struct RotateZFunction : Function<keywords::RotateZ, Angle<>>
  {
  };
}
