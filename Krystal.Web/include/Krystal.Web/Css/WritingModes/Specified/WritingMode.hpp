#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'writing-mode'> = horizontal-tb | vertical-rl | vertical-lr | sideways-rl | sideways-lr
  /// @see https://drafts.csswg.org/css-writing-modes-4/#propdef-writing-mode
  struct WritingMode : OneOf<keywords::HorizontalTb, keywords::VerticalLr, keywords::VerticalRl,
                             keywords::SidewaysLr, keywords::SidewaysRl>
  {
    using OneOf::OneOf;
  };
}
