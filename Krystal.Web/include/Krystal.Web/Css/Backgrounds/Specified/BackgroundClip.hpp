#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  // <bg-clip> = <visual-box> | border-area | text
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-clip
  /// @brief An item of `background-clip`.
  using BackgroundClip = Variant<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox,
                                 keywords::BorderArea, keywords::Text>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::BackgroundClip> = true;
}
