#pragma once

#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The `align-self` of a box's children that don't set their own.
  /// @grammar <'align-items'> = normal | stretch | <baseline-position> | <overflow-position>? <self-position>
  /// @see https://drafts.csswg.org/css-align/#propdef-align-items
  struct AlignItems
      : OneOf<keywords::Normal, keywords::Stretch, BaselinePosition, PositionalAlignment<SelfPosition>>
  {
    using OneOf::OneOf;
  };
}
