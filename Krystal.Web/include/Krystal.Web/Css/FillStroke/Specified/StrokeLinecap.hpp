#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'stroke-linecap'> = butt | round | square
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-linecap
  struct StrokeLinecap : OneOf<keywords::Butt, keywords::Round, keywords::Square>
  {
    using OneOf::OneOf;
  };
}
