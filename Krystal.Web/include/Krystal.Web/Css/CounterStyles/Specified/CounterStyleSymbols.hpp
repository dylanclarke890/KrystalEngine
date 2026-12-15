#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/Types/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'symbols'> = <symbol>+
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-symbols
  using CounterStyleSymbols = SpaceSeparated<SmallList<CounterStyleSymbol, 0>>;
}
