#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'overflow-anchor'> = none | auto
  /// @see https://drafts.csswg.org/css-scroll-anchoring-1/#propdef-overflow-anchor
  struct OverflowAnchor : OneOf<keywords::None, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
