#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <paint-box> = <visual-box> | fill-box | stroke-box
  /// @see https://drafts.csswg.org/css-box-4/#typedef-paint-box
  struct PaintBox : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox, keywords::FillBox,
                          keywords::StrokeBox>
  {
    using OneOf::OneOf;
  };
}
