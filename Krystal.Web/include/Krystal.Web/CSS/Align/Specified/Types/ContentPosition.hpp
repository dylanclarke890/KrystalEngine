#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Where a box's content is aligned in it.
  /// @note `flex-start` and `flex-end` are legacy value aliases of `flow-start` and `flow-end`: they're kept
  /// as written, and compute to them.
  /// @grammar <content-position> = center | start | end | flow-start | flow-end | flex-start | flex-end
  /// @see https://drafts.csswg.org/css-align/#typedef-content-position
  struct ContentPosition : OneOf<keywords::Center, keywords::Start, keywords::End, keywords::FlowStart,
                                 keywords::FlowEnd, keywords::FlexStart, keywords::FlexEnd>
  {
    using OneOf::OneOf;
  };
}
