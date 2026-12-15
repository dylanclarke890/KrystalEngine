#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the containing block's inline axis.
  struct LogicalAreaInline : OneOf<keywords::InlineStart, keywords::Center, keywords::InlineEnd,
                                   keywords::SpanInlineStart, keywords::SpanInlineEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
