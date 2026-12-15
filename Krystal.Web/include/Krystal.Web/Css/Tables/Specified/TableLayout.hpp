#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'table-layout'> = auto | fixed
  /// @see https://drafts.csswg.org/css-tables-3/#propdef-table-layout
  struct TableLayout : OneOf<keywords::Auto, keywords::Fixed>
  {
    using OneOf::OneOf;
  };
}
