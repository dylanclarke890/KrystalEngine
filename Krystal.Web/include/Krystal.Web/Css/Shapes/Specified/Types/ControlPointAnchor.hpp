#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <control-point-anchor> = start | end | origin
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-control-point-anchor
  struct ControlPointAnchor : OneOf<keywords::Start, keywords::End, keywords::Origin>
  {
    using OneOf::OneOf;
  };
}
