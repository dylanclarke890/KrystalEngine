#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-combine-upright'> = none | all | [ digits <integer [2,4]>? ]
  /// @see https://drafts.csswg.org/css-writing-modes-4/#propdef-text-combine-upright
  // FIXME: Support digits.
  struct TextCombineUpright : OneOf<keywords::None, keywords::All>
  {
    using OneOf::OneOf;
  };
}
