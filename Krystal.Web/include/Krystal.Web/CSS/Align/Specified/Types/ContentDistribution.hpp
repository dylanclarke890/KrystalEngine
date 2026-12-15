#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <content-distribution> = space-between | space-around | space-evenly | stretch
  /// @see https://drafts.csswg.org/css-align/#typedef-content-distribution
  struct ContentDistribution
      : OneOf<keywords::SpaceBetween, keywords::SpaceAround, keywords::SpaceEvenly, keywords::Stretch>
  {
    using OneOf::OneOf;
  };
}
