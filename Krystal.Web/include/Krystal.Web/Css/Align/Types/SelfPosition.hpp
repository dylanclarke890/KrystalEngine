#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <self-position> = center | start | end | self-start | self-end | flow-start | flow-end
  //                   | flex-start | flex-end
  // https://drafts.csswg.org/css-align/#typedef-self-position
  // FIXME: No flow-start or flow-end.
  // FIXME: anchor-center is a value of justify-self and align-self only, but being here makes justify-items
  // and align-items accept it too.
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  using SelfPosition =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlexStart, keywords::FlexEnd, keywords::AnchorCenter>;

  // [ <self-position> | left | right ]
  using SelfPositionOrLeftRight =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlexStart, keywords::FlexEnd, keywords::AnchorCenter, keywords::Left, keywords::Right>;
}
