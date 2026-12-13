#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'border-collapse'> = separate | collapse
  // https://drafts.csswg.org/css-tables-3/#propdef-border-collapse
  struct BorderCollapse : OneOf<keywords::Separate, keywords::Collapse>
  {
    using OneOf::OneOf;
  };
}
