#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // rotate3d( <number> , <number> , <number> , [ <angle> | <zero> ] )
  struct Rotate3DFunction
      : Function<keywords::Rotate3d, CommaSeparated<Tuple<Number<>, Number<>, Number<>, Angle<>>>>
  {
  };
}
