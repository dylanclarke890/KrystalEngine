#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <numeric-fraction-values> = [ diagonal-fractions | stacked-fractions ]
  struct NumericFractionValues : OneOf<keywords::DiagonalFractions, keywords::StackedFractions>
  {
    using OneOf::OneOf;
  };
}
