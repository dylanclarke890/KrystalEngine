#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // translate3d( <length-percentage> , <length-percentage> , <length> )
  struct Translate3DFunction
      : Function<keywords::Translate3d,
                 CommaSeparated<AggregateTuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>
  {
  };
}
