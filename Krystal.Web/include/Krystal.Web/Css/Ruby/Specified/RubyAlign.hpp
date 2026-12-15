#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'ruby-align'> = start | center | space-between | space-around
  /// @see https://drafts.csswg.org/css-ruby-1/#propdef-ruby-align
  struct RubyAlign : OneOf<keywords::Start, keywords::Center, keywords::SpaceBetween, keywords::SpaceAround>
  {
    using OneOf::OneOf;
  };
}
