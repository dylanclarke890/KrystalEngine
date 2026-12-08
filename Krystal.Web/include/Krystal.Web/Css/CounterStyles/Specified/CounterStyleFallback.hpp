#pragma once

#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"

namespace krys::web::css::specified
{
  // <'fallback'> = <counter-style-name>
  // https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-fallback
  using CounterStyleFallback = CustomIdentifier;
}
