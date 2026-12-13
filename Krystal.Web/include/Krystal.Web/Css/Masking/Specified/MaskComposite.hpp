#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <compositing-operator> = add | subtract | intersect | exclude
  // https://drafts.csswg.org/css-masking-1/#typedef-compositing-operator
  struct MaskComposite : OneOf<keywords::Add, keywords::Subtract, keywords::Intersect, keywords::Exclude>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskComposite> = true;
}
