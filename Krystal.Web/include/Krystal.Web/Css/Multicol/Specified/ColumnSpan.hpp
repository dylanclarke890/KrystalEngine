#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'column-span'> = none | <integer [1,∞]> | all | auto
  // https://drafts.csswg.org/css-multicol-1/#propdef-column-span
  struct ColumnSpan : OneOf<keywords::None, keywords::All>
  {
    using OneOf::OneOf;
  };
}
