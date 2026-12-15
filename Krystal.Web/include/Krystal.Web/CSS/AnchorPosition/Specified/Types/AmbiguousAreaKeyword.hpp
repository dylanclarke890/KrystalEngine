#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the block axis if it's first and the inline axis if it's second, of the containing
  /// block.
  struct AmbiguousAreaKeyword : OneOf<keywords::Start, keywords::Center, keywords::End, keywords::SpanStart,
                                      keywords::SpanEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
