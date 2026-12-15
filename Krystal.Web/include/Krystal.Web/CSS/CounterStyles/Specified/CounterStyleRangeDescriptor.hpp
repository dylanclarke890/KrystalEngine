#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/CounterStyles/Specified/Types/CounterStyleRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'range'> = [ [ <integer> | infinite ]{2} ]# | auto
  /// @see https://drafts.csswg.org/css-counter-styles-3/#descdef-counter-style-range
  struct CounterStyleRangeDescriptor : OneOf<keywords::Auto, CommaSeparated<SmallList<CounterStyleRange, 0>>>
  {
    using OneOf::OneOf;
  };
}
