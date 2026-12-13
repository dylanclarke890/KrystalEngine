#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'field-sizing'> = fixed | content
  // https://drafts.csswg.org/css-ui-4/#propdef-field-sizing
  struct FieldSizing : OneOf<keywords::Fixed, keywords::Content>
  {
    using OneOf::OneOf;
  };
}
