#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ row | column ]
  struct GridAutoFlowDirection : OneOf<keywords::Row, keywords::Column>
  {
    using OneOf::OneOf;
  };
}
