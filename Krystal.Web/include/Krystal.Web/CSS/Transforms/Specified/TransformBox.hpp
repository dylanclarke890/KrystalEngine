#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'transform-box'> = content-box | border-box | fill-box | stroke-box | view-box
  /// @see https://drafts.csswg.org/css-transforms-1/#propdef-transform-box
  struct TransformBox : OneOf<keywords::StrokeBox, keywords::ContentBox, keywords::BorderBox,
                              keywords::FillBox, keywords::ViewBox>
  {
    using OneOf::OneOf;
  };
}
