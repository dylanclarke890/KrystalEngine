#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-box-trim'> = none | trim-start | trim-end | trim-both
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-text-box-trim
  // FIXME: Support inline-sizing, `normal | stretch`.
  struct TextBoxTrim : OneOf<keywords::None, keywords::TrimStart, keywords::TrimEnd, keywords::TrimBoth>
  {
    using OneOf::OneOf;
  };
}
