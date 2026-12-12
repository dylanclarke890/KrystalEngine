#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <self-position> = center | start | end | self-start | self-end | flex-start | flex-end, and anchor-center
  // https://drafts.csswg.org/css-align/#typedef-self-position
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  using SelfPosition =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlexStart, keywords::FlexEnd, keywords::AnchorCenter>;

  // [ <self-position> | left | right ]
  using SelfPositionOrLeftRight =
    Variant<keywords::Center, keywords::Start, keywords::End, keywords::SelfStart, keywords::SelfEnd,
            keywords::FlexStart, keywords::FlexEnd, keywords::AnchorCenter, keywords::Left, keywords::Right>;
}
