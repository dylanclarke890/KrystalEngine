#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-behavior'> = auto | smooth
  /// @see https://drafts.csswg.org/css-overflow-3/#propdef-scroll-behavior
  struct ScrollBehavior : OneOf<keywords::Auto, keywords::Smooth>
  {
    using OneOf::OneOf;
  };
}
