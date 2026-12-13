#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'backface-visibility'> = visible | hidden
  // https://drafts.csswg.org/css-transforms-2/#propdef-backface-visibility
  struct BackfaceVisibility : OneOf<keywords::Visible, keywords::Hidden>
  {
    using OneOf::OneOf;
  };
}
