#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <bg-clip> = <visual-box> | border-area | text
  // https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-clip
  /// @brief An item of `background-clip`.
  struct BackgroundClip : OneOf<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox,
                                keywords::BorderArea, keywords::Text>
  {
    using OneOf::OneOf;
  };
}
