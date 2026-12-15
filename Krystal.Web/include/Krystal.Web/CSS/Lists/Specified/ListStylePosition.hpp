#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'list-style-position'> = inside | outside
  /// @see https://drafts.csswg.org/css-lists-3/#propdef-list-style-position
  // FIXME: Support marker-side, `match-self | match-parent`.
  struct ListStylePosition : OneOf<keywords::Outside, keywords::Inside>
  {
    using OneOf::OneOf;
  };
}
