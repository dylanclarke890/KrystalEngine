#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <numeric-figure-values> = [ lining-nums | oldstyle-nums ]
  struct NumericFigureValues : OneOf<keywords::LiningNums, keywords::OldstyleNums>
  {
    using OneOf::OneOf;
  };
}
