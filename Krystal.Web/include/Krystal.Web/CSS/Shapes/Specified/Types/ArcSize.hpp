#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <arc-size> = large | small
  /// @see https://drafts.csswg.org/css-shapes-1/#typedef-shape-arc-size
  struct ArcSize : OneOf<keywords::Large, keywords::Small>
  {
    using OneOf::OneOf;
  };
}
