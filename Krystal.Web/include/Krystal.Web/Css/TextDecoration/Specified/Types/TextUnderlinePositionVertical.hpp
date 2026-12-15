#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ under | from-font ]
  struct TextUnderlinePositionVertical : OneOf<keywords::Under, keywords::FromFont>
  {
    using OneOf::OneOf;
  };
}
