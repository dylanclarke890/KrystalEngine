#pragma once

#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/PositionAreaValue.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The area of the grid around its anchor that a positioned box is put in.
  /// @grammar <'position-area'> = none | <position-area>
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-area
  struct PositionArea : OneOf<keywords::None, PositionAreaValue>
  {
    using OneOf::OneOf;
  };
}
