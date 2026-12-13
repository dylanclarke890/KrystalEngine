#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'transform-box'> = content-box | border-box | fill-box | stroke-box | view-box
  // https://drafts.csswg.org/css-transforms-1/#propdef-transform-box
  struct TransformBox : OneOf<keywords::StrokeBox, keywords::ContentBox, keywords::BorderBox,
                              keywords::FillBox, keywords::ViewBox>
  {
    using OneOf::OneOf;
  };
}
