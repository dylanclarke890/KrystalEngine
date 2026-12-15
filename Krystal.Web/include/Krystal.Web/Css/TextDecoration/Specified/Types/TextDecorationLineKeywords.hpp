#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `underline || overline || line-through || blink`.
  struct TextDecorationLineKeywords
      : AnyOf<keywords::Underline, keywords::Overline, keywords::LineThrough, keywords::Blink>
  {
    using AnyOf::AnyOf;
  };
}
