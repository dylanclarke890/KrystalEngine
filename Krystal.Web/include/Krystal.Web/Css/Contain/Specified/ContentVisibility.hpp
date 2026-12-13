#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'content-visibility'> = visible | auto | hidden
  // https://drafts.csswg.org/css-contain-2/#propdef-content-visibility
  struct ContentVisibility : OneOf<keywords::Visible, keywords::Auto, keywords::Hidden>
  {
    using OneOf::OneOf;
  };
}
