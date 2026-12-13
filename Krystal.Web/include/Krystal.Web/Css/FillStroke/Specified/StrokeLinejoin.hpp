#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'stroke-linejoin'> = miter | round | bevel
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-linejoin
  struct StrokeLinejoin : OneOf<keywords::Miter, keywords::Round, keywords::Bevel>
  {
    using OneOf::OneOf;
  };
}
