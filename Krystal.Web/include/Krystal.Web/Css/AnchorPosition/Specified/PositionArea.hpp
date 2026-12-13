#pragma once

#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAreaKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The area of the grid around its anchor that a positioned box is put in.
  // <'position-area'> = none | <position-area>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-area
  struct PositionArea : OneOf<keywords::None, PositionAreaKeywords>
  {
    using OneOf::OneOf;
  };
}
