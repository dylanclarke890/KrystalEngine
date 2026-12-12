#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <single-animation-fill-mode> = none | forwards | backwards | both
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-fill-mode
  using SingleAnimationFillMode =
    Variant<keywords::None, keywords::Forwards, keywords::Backwards, keywords::Both>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationFillMode> = true;
}
