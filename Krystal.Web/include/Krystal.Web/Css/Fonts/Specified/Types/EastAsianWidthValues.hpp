#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <east-asian-width-values> = full-width | proportional-width
  struct EastAsianWidthValues : OneOf<keywords::FullWidth, keywords::ProportionalWidth>
  {
    using OneOf::OneOf;
  };
}
