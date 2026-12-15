#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <visual-box> = content-box | padding-box | border-box
  /// @see https://drafts.csswg.org/css-box-4/#typedef-visual-box
  struct VisualBox : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox>
  {
    using OneOf::OneOf;
  };
}
