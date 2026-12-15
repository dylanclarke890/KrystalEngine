#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // translate3d( <length-percentage> , <length-percentage> , <length> )
  struct Translate3DFunction
      : Function<keywords::Translate3d,
                 CommaSeparated<Tuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>
  {
  };
}
