#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-display'> = auto | block | swap | fallback | optional
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-display
  struct FontDisplay
      : OneOf<keywords::Auto, keywords::Block, keywords::Swap, keywords::Fallback, keywords::Optional>
  {
    using OneOf::OneOf;
  };
}
