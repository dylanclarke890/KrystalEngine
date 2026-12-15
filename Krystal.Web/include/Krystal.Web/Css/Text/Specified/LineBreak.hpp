#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'line-break'> = auto | loose | normal | strict | anywhere
  /// @see https://drafts.csswg.org/css-text-3/#propdef-line-break
  struct LineBreak : OneOf<keywords::Auto, keywords::Loose, keywords::Normal, keywords::Strict,
                           keywords::InternalAfterWhiteSpace, keywords::Anywhere>
  {
    using OneOf::OneOf;
  };
}
