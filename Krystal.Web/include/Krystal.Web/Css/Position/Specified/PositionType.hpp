#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'position'> = static | relative | absolute | sticky | fixed
  /// @see https://drafts.csswg.org/css-position-3/#propdef-position
  struct PositionType
      : OneOf<keywords::Static, keywords::Relative, keywords::Absolute, keywords::Sticky, keywords::Fixed>
  {
    using OneOf::OneOf;
  };
}
