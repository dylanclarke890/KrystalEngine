#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'empty-cells'> = show | hide
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-empty-cells
  struct EmptyCells : OneOf<keywords::Show, keywords::Hide>
  {
    using OneOf::OneOf;
  };
}
