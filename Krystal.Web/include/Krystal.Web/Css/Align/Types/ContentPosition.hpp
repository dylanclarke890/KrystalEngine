#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <content-position> = center | start | end | flow-start | flow-end | flex-start | flex-end
  // https://drafts.csswg.org/css-align/#typedef-content-position
  // FIXME: No flow-start or flow-end.
  using ContentPosition =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::FlexStart, keywords::FlexEnd>;

  // [ <content-position> | left | right ]
  using ContentPositionOrLeftRight =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::FlexStart, keywords::FlexEnd,
            keywords::Left, keywords::Right>;
}
