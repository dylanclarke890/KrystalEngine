#pragma once

#include "Krystal.Web/Css/Sizing/Specified/PreferredSize.hpp"

namespace krys::web::css::specified
{
  // <'min-width'> = auto | min-content | max-content | fit-content | stretch | <length-percentage [0,∞]>
  // https://drafts.csswg.org/css-sizing-3/#min-size-properties
  using MinimumSize = PreferredSize;
}
