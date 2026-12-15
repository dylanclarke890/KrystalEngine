#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-behavior'> = auto | smooth
  /// @see https://drafts.csswg.org/css-overflow-3/#propdef-scroll-behavior
  struct ScrollBehavior : OneOf<keywords::Auto, keywords::Smooth>
  {
    using OneOf::OneOf;
  };
}
