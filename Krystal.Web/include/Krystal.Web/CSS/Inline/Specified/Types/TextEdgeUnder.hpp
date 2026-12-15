#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A text under edge.
  /// @grammar [ text | alphabetic | ideographic | ideographic-ink ]
  /// @see https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  struct TextEdgeUnder
      : OneOf<keywords::Text, keywords::Alphabetic, keywords::Ideographic, keywords::IdeographicInk>
  {
    using OneOf::OneOf;
  };
}
