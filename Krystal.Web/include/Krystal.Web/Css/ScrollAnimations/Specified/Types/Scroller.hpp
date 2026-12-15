#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <scroller> = root | nearest | self
  /// @see https://drafts.csswg.org/scroll-animations-1/#typedef-scroller
  struct Scroller : OneOf<keywords::Root, keywords::Nearest, keywords::Self>
  {
    using OneOf::OneOf;
  };
}
