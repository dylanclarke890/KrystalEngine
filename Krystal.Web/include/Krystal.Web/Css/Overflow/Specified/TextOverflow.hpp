#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-overflow'> = clip | ellipsis
  // https://drafts.csswg.org/css-overflow-3/#propdef-text-overflow
  struct TextOverflow : OneOf<keywords::Clip, keywords::Ellipsis>
  {
    using OneOf::OneOf;
  };
}
