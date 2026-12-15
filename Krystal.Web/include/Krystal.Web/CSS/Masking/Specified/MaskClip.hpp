#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-clip`.
  // FIXME: Support the other boxes of <coord-box>.
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-clip
  struct MaskClip : OneOf<keywords::BorderBox, keywords::PaddingBox, keywords::ContentBox, keywords::NoClip>
  {
    using OneOf::OneOf;
  };
}
