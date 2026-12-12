#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <compositing-operator> = add | subtract | intersect | exclude
  // https://drafts.csswg.org/css-masking-1/#typedef-compositing-operator
  using MaskComposite = Variant<keywords::Add, keywords::Subtract, keywords::Intersect, keywords::Exclude>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskComposite> = true;
}
