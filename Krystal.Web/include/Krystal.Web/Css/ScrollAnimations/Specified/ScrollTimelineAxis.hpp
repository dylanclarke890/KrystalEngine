#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <axis> = block | inline | x | y
  // https://drafts.csswg.org/scroll-animations-1/#typedef-axis
  struct ScrollTimelineAxis : OneOf<keywords::Block, keywords::Inline, keywords::X, keywords::Y>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::ScrollTimelineAxis> = true;
}
