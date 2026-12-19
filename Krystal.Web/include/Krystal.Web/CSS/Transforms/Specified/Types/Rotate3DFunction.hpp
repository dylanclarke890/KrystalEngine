#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // rotate3d( <number> , <number> , <number> , [ <angle> | <zero> ] )
  struct Rotate3DFunction
      : Function<keywords::Rotate3d, CommaSeparated<AggregateTuple<Number<>, Number<>, Number<>, Angle<>>>>
  {
  };
}
