#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <integer> | infinite
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-range
  struct CounterStyleRangeBound : OneOf<keywords::Infinite, Integer<>>
  {
    using OneOf::OneOf;
  };
}
