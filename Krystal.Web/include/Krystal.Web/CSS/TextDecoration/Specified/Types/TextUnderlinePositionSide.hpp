#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ left | right ]
  struct TextUnderlinePositionSide : OneOf<keywords::Left, keywords::Right>
  {
    using OneOf::OneOf;
  };
}
