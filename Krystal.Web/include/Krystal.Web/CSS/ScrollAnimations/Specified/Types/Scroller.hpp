#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <scroller> = root | nearest | self
  /// @see https://drafts.csswg.org/scroll-animations-1/#typedef-scroller
  struct Scroller : OneOf<keywords::Root, keywords::Nearest, keywords::Self>
  {
    using OneOf::OneOf;
  };
}
