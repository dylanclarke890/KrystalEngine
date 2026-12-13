#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'font-kerning'> = auto | normal | none
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-kerning
  struct FontKerning : OneOf<keywords::Auto, keywords::Normal, keywords::None>
  {
    using OneOf::OneOf;
  };
}
