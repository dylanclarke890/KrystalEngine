#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief A text over edge.
  // [ text | cap | ex | ideographic | ideographic-ink ]
  // https://drafts.csswg.org/css-inline-3/#typedef-text-edge
  struct TextEdgeOver
      : OneOf<keywords::Text, keywords::Cap, keywords::Ex, keywords::Ideographic, keywords::IdeographicInk>
  {
    using OneOf::OneOf;
  };
}
