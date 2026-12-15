#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <layout-box> = <visual-box> | margin-box
  /// @see https://drafts.csswg.org/css-box-4/#typedef-layout-box
  struct LayoutBox
      : OneOf<keywords::ContentBox, keywords::PaddingBox, keywords::BorderBox, keywords::MarginBox>
  {
    using OneOf::OneOf;
  };
}
