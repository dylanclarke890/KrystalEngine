#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'float'> = none | left | right | inline-start | inline-end
  // https://www.w3.org/TR/CSS22/visuren.html#float-position
  struct Float
      : OneOf<keywords::None, keywords::Left, keywords::Right, keywords::InlineStart, keywords::InlineEnd>
  {
    using OneOf::OneOf;
  };
}
