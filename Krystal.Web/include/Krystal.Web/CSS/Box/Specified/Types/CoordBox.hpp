#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <coord-box> = <paint-box> | view-box
  /// @see https://drafts.csswg.org/css-box-4/#typedef-coord-box
  struct CoordBox : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox, keywords::FillBox,
                          keywords::StrokeBox, keywords::ViewBox>
  {
    using OneOf::OneOf;
  };
}
