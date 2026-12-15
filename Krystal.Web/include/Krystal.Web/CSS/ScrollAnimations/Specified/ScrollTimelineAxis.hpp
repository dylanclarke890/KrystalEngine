#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <axis> = block | inline | x | y
  /// @see https://drafts.csswg.org/scroll-animations-1/#typedef-axis
  struct ScrollTimelineAxis : OneOf<keywords::Block, keywords::Inline, keywords::X, keywords::Y>
  {
    using OneOf::OneOf;
  };
}
