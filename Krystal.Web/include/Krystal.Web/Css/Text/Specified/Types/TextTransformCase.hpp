#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ capitalize | uppercase | lowercase ]
  struct TextTransformCase : OneOf<keywords::Capitalize, keywords::Uppercase, keywords::Lowercase>
  {
    using OneOf::OneOf;
  };
}
