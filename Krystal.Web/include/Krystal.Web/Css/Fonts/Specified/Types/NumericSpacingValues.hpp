#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <numeric-spacing-values> = [ proportional-nums | tabular-nums ]
  struct NumericSpacingValues : OneOf<keywords::ProportionalNums, keywords::TabularNums>
  {
    using OneOf::OneOf;
  };
}
