#pragma once

#include "Krystal.Web/Css/Grid/Specified/Types/GridTrackBreadth.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridTrackFitContent.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridTrackMinMax.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <track-size> = <track-breadth> | minmax( <inflexible-breadth> , <track-breadth> ) |
  //                fit-content( <length-percentage [0,∞]> )
  // https://drafts.csswg.org/css-grid-2/#typedef-track-size
  struct GridTrackSize : OneOf<GridTrackBreadth, GridTrackMinMax, GridTrackFitContent>
  {
    using OneOf::OneOf;
  };
}
