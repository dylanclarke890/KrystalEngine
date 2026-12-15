#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <geometry-box> = <shape-box> | fill-box | stroke-box | view-box
  /// @grammar <shape-box> = <visual-box> | margin-box
  /// @grammar <visual-box> = content-box | padding-box | border-box
  /// @see https://drafts.csswg.org/css-masking-1/#typedef-geometry-box
  struct GeometryBox : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox,
                             keywords::MarginBox, keywords::FillBox, keywords::StrokeBox, keywords::ViewBox>
  {
    using OneOf::OneOf;
  };
}
