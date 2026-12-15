#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-snap-stop'> = normal | always
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-stop
  struct ScrollSnapStop : OneOf<keywords::Normal, keywords::Always>
  {
    using OneOf::OneOf;
  };
}
