#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <repetition> = repeat | space | round | no-repeat
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-repetition
  struct Repetition : OneOf<keywords::Repeat, keywords::Space, keywords::Round, keywords::NoRepeat>
  {
    using OneOf::OneOf;
  };
}
