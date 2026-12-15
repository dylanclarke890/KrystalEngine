#pragma once

#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleName.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'fallback'> = <counter-style-name>
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-fallback
  using CounterStyleFallback = CounterStyleName;
}
