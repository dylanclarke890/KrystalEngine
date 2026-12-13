#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'font-synthesis-style'> = auto | none
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-style
  struct FontSynthesisStyle : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}
