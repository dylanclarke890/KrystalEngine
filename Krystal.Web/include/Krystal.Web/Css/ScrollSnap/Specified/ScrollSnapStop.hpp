#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'scroll-snap-stop'> = normal | always
  // https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-stop
  struct ScrollSnapStop : OneOf<keywords::Normal, keywords::Always>
  {
    using OneOf::OneOf;
  };
}
