#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'input-security'> = auto | none
  // https://drafts.csswg.org/css-forms-1/#propdef-input-security
  struct InputSecurity : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}
