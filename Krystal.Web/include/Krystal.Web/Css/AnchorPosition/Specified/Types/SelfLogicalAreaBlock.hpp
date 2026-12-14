#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A keyword for the box's own block axis.
  struct SelfLogicalAreaBlock
      : OneOf<keywords::SelfBlockStart, keywords::Center, keywords::SelfBlockEnd,
              keywords::SpanSelfBlockStart, keywords::SpanSelfBlockEnd, keywords::SpanAll>
  {
    using OneOf::OneOf;
  };
}
