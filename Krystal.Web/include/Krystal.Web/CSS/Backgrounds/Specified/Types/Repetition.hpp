#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <repetition> = repeat | space | round | no-repeat
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-repetition
  struct Repetition : OneOf<keywords::Repeat, keywords::Space, keywords::Round, keywords::NoRepeat>
  {
    using OneOf::OneOf;
  };
}
