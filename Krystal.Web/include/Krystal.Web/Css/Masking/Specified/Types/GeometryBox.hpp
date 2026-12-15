#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <geometry-box> = <shape-box> | fill-box | stroke-box | view-box
  // <shape-box> = <visual-box> | margin-box
  // <visual-box> = content-box | padding-box | border-box
  // https://drafts.csswg.org/css-masking-1/#typedef-geometry-box
  struct GeometryBox : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox,
                             keywords::MarginBox, keywords::FillBox, keywords::StrokeBox, keywords::ViewBox>
  {
    using OneOf::OneOf;
  };
}
