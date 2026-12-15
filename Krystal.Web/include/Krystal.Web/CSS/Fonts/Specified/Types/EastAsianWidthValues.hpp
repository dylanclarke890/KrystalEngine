#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <east-asian-width-values> = full-width | proportional-width
  struct EastAsianWidthValues : OneOf<keywords::FullWidth, keywords::ProportionalWidth>
  {
    using OneOf::OneOf;
  };
}
