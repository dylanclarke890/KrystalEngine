#pragma once

#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::specified
{
  /// @brief `auto` is held as an empty color, so it takes no more room than a color.
  /// @grammar <'accent-color'> = auto | <color>
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-accent-color
  struct AccentColor : ValueOrKeyword<Color, keywords::Auto>
  {
    using ValueOrKeyword::ValueOrKeyword;
  };
}
