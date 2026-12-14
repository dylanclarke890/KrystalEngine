#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the box's own inline axis.
  struct SelfLogicalAreaInline
      : OneOf<keywords::SelfInlineStart, keywords::Center, keywords::SelfInlineEnd,
              keywords::SpanSelfInlineStart, keywords::SpanSelfInlineEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
