#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <arc-sweep> = cw | ccw
  /// @see https://drafts.csswg.org/css-shapes-1/#typedef-shape-arc-sweep
  struct ArcSweep : OneOf<keywords::Cw, keywords::Ccw>
  {
    using OneOf::OneOf;
  };
}
