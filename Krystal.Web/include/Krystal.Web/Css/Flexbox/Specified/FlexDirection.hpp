#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'flex-direction'> = row | row-reverse | column | column-reverse
  /// @see https://drafts.csswg.org/css-flexbox-1/#propdef-flex-direction
  struct FlexDirection : OneOf<keywords::Row, keywords::RowReverse, keywords::Column, keywords::ColumnReverse>
  {
    using OneOf::OneOf;
  };
}
