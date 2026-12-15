#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A text over edge.
  /// @grammar [ text | cap | ex | ideographic | ideographic-ink ]
  /// @see https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  struct TextEdgeOver
      : OneOf<keywords::Text, keywords::Cap, keywords::Ex, keywords::Ideographic, keywords::IdeographicInk>
  {
    using OneOf::OneOf;
  };
}
