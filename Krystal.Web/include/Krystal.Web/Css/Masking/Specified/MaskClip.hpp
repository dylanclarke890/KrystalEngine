#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-clip`.
  // FIXME: Support the other boxes of <coord-box>.
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-clip
  struct MaskClip : OneOf<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox, keywords::NoClip>
  {
    using OneOf::OneOf;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::MaskClip> = true;
}
