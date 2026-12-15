#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the block axis if it's first and the inline axis if it's second, of the box itself.
  struct SelfAmbiguousAreaKeyword : OneOf<keywords::SelfStart, keywords::Center, keywords::SelfEnd,
                                          keywords::SpanSelfStart, keywords::SpanSelfEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
