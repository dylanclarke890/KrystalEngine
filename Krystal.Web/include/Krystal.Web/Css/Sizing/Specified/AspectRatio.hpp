#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Ratio.hpp"

namespace krys::web::css::specified
{
  // <'aspect-ratio'> = auto || <ratio>
  // https://drafts.csswg.org/css-sizing-4/#propdef-aspect-ratio
  struct AspectRatio : AnyOf<keywords::Auto, Ratio>
  {
    using AnyOf::AnyOf;
  };
}
