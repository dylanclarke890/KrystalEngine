#pragma once

#include "Krystal.Web/Css/Grid/Specified/Types/GridInflexibleBreadth.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridTrackBreadth.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  // minmax( <inflexible-breadth> , <track-breadth> )
  struct GridTrackMinMax
      : Function<keywords::Minmax, CommaSeparated<Pair<GridInflexibleBreadth, GridTrackBreadth>>>
  {
  };
}
