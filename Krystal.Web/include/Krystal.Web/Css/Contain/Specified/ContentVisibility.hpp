#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'content-visibility'> = visible | auto | hidden
  /// @see https://drafts.csswg.org/css-contain-2/#propdef-content-visibility
  struct ContentVisibility : OneOf<keywords::Visible, keywords::Auto, keywords::Hidden>
  {
    using OneOf::OneOf;
  };
}
