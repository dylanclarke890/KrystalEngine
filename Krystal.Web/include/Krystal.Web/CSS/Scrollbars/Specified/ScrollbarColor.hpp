#pragma once

#include "Krystal.Web/CSS/Scrollbars/Specified/Types/ScrollbarColorParts.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scrollbar-color'> = auto | <color>{2}
  /// @see https://drafts.csswg.org/css-scrollbars-1/#propdef-scrollbar-color
  struct ScrollbarColor : OneOf<keywords::Auto, ScrollbarColorParts>
  {
    using OneOf::OneOf;
  };
}
