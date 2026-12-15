#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'float'> = none | left | right | inline-start | inline-end
  /// @see https://drafts.csswg.org/css-logical-1/#float-clear
  struct Float
      : OneOf<keywords::None, keywords::Left, keywords::Right, keywords::InlineStart, keywords::InlineEnd>
  {
    using OneOf::OneOf;
  };
}
