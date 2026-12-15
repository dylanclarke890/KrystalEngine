#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <control-point-anchor> = start | end | origin
  /// @see https://drafts.csswg.org/css-shapes-1/#typedef-shape-control-point-anchor
  struct ControlPointAnchor : OneOf<keywords::Start, keywords::End, keywords::Origin>
  {
    using OneOf::OneOf;
  };
}
