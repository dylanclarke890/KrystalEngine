#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // rotateY( [ <angle> | <zero> ] )
  struct RotateYFunction : Function<keywords::RotateY, Angle<>>
  {
  };
}
