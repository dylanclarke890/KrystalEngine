#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the containing block's block axis.
  struct LogicalAreaBlock : OneOf<keywords::BlockStart, keywords::Center, keywords::BlockEnd,
                                  keywords::SpanBlockStart, keywords::SpanBlockEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
