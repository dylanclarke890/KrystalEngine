#pragma once

#include "Krystal.Web/CSS/Grid/Specified/Types/GridInflexibleBreadth.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridTrackBreadth.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  // minmax( <inflexible-breadth> , <track-breadth> )
  struct GridTrackMinMax
      : Function<keywords::Minmax, CommaSeparated<Pair<GridInflexibleBreadth, GridTrackBreadth>>>
  {
  };
}
