#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'column-span'> = none | all
  /// @see https://drafts.csswg.org/css-multicol-1/#propdef-column-span
  // FIXME: Take css-multicol-2's <integer [1,∞]>.
  struct ColumnSpan : OneOf<keywords::None, keywords::All>
  {
    using OneOf::OneOf;
  };
}
