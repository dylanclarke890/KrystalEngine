#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-wrap-style'> = auto | balance | stable | pretty | avoid-orphans
  // https://drafts.csswg.org/css-text-4/#propdef-text-wrap-style
  struct TextWrapStyle : OneOf<keywords::Auto, keywords::Balance, keywords::Pretty, keywords::Stable>
  {
    using OneOf::OneOf;
  };
}
