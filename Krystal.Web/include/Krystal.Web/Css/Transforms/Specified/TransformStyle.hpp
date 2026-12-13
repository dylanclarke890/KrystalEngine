#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'transform-style'> = flat | preserve-3d
  // https://drafts.csswg.org/css-transforms-2/#propdef-transform-style
  struct TransformStyle : OneOf<keywords::Flat, keywords::Preserve3d>
  {
    using OneOf::OneOf;
  };
}
