#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CommaSeparatedTuple.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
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
  using GridTrackMinMax =
    FunctionNotation<ValueId::Minmax, CommaSeparatedTuple<GridInflexibleBreadth, GridTrackBreadth>>;

  // fit-content( <length-percentage [0,∞]> )
  using GridTrackFitContent = FunctionNotation<ValueId::FitContent, LengthPercentage<NonNegative>>;

  // <track-size> = <track-breadth> | minmax( <inflexible-breadth> , <track-breadth> ) |
  //                fit-content( <length-percentage [0,∞]> )
  // https://drafts.csswg.org/css-grid-2/#typedef-track-size
  using GridTrackSize = Variant<GridTrackBreadth, GridTrackMinMax, GridTrackFitContent>;

  /// @brief `grid-auto-columns`' and `grid-auto-rows`' value.
  // <track-size>+
  // https://drafts.csswg.org/css-grid-2/#propdef-grid-auto-columns
  using GridTrackSizes = SpaceSeparatedList<GridTrackSize>;
}

namespace krys::web::css
{
  // Instantiated in GridTrackSizes.cpp.
  extern template struct SpecifiedType<specified::GridTrackSizes>;
}
