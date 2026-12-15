#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ left | right ]
  struct TextUnderlinePositionSide : OneOf<keywords::Left, keywords::Right>
  {
    using OneOf::OneOf;
  };
}
