#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <track-breadth> = <length-percentage [0,∞]> | <flex [0,∞]> | min-content | max-content | auto
  struct GridTrackBreadth : OneOf<LengthPercentage<NonNegative>, Flex<NonNegative>, keywords::MinContent,
                                  keywords::MaxContent, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
