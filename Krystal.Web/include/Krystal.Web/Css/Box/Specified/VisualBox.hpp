#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <visual-box> = content-box | padding-box | border-box
  // https://drafts.csswg.org/css-box-4/#typedef-visual-box
  using VisualBox = Variant<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::VisualBox> = true;
}
