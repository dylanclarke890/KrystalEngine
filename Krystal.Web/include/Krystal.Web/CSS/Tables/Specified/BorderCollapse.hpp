#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'border-collapse'> = separate | collapse
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-border-collapse
  struct BorderCollapse : OneOf<keywords::Separate, keywords::Collapse>
  {
    using OneOf::OneOf;
  };
}
