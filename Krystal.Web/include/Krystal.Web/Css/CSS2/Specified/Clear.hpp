#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'clear'> = none | left | right | inline-start | inline-end | both
  // https://drafts.csswg.org/css-logical-1/#float-clear
  struct Clear : OneOf<keywords::None, keywords::Left, keywords::Right, keywords::InlineStart,
                       keywords::InlineEnd, keywords::Both>
  {
    using OneOf::OneOf;
  };
}
