#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <single-animation-direction> = normal | reverse | alternate | alternate-reverse
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-direction
  using SingleAnimationDirection =
    Variant<keywords::Normal, keywords::Reverse, keywords::Alternate, keywords::AlternateReverse>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationDirection> = true;
}
