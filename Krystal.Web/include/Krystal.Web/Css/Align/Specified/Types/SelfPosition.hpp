#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief Where a box is aligned in its container.
  /// @note `flex-start` and `flex-end` are legacy value aliases of `flow-start` and `flow-end`: they're kept
  /// as written, and compute to them.
  // <self-position> = center | start | end | self-start | self-end | flow-start | flow-end
  //                   | flex-start | flex-end
  // https://drafts.csswg.org/css-align/#typedef-self-position
  using SelfPosition =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlowStart, keywords::FlowEnd, keywords::FlexStart, keywords::FlexEnd>;
}
