#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'overflow-wrap'> = normal | break-word | anywhere
  /// @see https://drafts.csswg.org/css-text-3/#propdef-overflow-wrap
  struct OverflowWrap : OneOf<keywords::Normal, keywords::BreakWord, keywords::Anywhere>
  {
    using OneOf::OneOf;
  };
}
