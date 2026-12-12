#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::specified
{
  // <'font-display'> = auto | block | swap | fallback | optional
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-display
  using FontDisplay =
    Variant<keywords::Auto, keywords::Block, keywords::Swap, keywords::Fallback, keywords::Optional>;
}
