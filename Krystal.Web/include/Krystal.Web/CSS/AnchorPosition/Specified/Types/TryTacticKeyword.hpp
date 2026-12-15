#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief One of `<try-tactic>`'s flips.
  struct TryTacticKeyword : OneOf<keywords::FlipBlock, keywords::FlipInline, keywords::FlipStart,
                                  keywords::FlipX, keywords::FlipY>
  {
    using OneOf::OneOf;
  };
}
