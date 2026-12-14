#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <inflexible-breadth> = <length-percentage [0,∞]> | min-content | max-content | auto
  using GridInflexibleBreadth =
    Variant<LengthPercentage<NonNegative>, keywords::MinContent, keywords::MaxContent, keywords::Auto>;

  // <track-breadth> = <length-percentage [0,∞]> | <flex [0,∞]> | min-content | max-content | auto
  using GridTrackBreadth = Variant<LengthPercentage<NonNegative>, Flex<NonNegative>, keywords::MinContent,
                                   keywords::MaxContent, keywords::Auto>;

  // minmax( <inflexible-breadth> , <track-breadth> )
  struct GridTrackMinMax
      : Function<keywords::Minmax, CommaSeparated<Tuple<GridInflexibleBreadth, GridTrackBreadth>>>
  {
  };

  // fit-content( <length-percentage [0,∞]> )
  struct GridTrackFitContent : Function<keywords::FitContent, LengthPercentage<NonNegative>>
  {
  };

  // <track-size> = <track-breadth> | minmax( <inflexible-breadth> , <track-breadth> ) |
  //                fit-content( <length-percentage [0,∞]> )
  // https://drafts.csswg.org/css-grid-2/#typedef-track-size
  using GridTrackSize = Variant<GridTrackBreadth, GridTrackMinMax, GridTrackFitContent>;
}
