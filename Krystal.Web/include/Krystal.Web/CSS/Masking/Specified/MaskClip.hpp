#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `mask-clip`.
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-clip
  struct MaskClip : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox, keywords::FillBox,
                          keywords::StrokeBox, keywords::ViewBox, keywords::NoClip>
  {
    using OneOf::OneOf;
  };
}
