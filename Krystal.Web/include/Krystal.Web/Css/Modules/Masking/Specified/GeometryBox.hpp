#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <geometry-box> = <shape-box> | fill-box | stroke-box | view-box
  // <shape-box> = <visual-box> | margin-box
  // <visual-box> = content-box | padding-box | border-box
  // https://drafts.csswg.org/css-masking-1/#typedef-geometry-box
  using GeometryBox = Variant<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox,
                              keywords::MarginBox, keywords::FillBox, keywords::StrokeBox, keywords::ViewBox>;
}
