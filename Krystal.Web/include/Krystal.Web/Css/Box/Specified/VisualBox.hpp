#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <visual-box> = content-box | padding-box | border-box
  // https://drafts.csswg.org/css-box-4/#typedef-visual-box
  struct VisualBox : OneOf<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::VisualBox> = true;
}
