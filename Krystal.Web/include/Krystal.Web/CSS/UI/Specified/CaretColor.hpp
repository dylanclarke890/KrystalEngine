#pragma once

#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"

namespace krys::web::css::specified
{
  /// @brief `auto` is held as an empty color, so it takes no more room than a color.
  /// @grammar <'caret-color'> = auto | <color> [ auto | <color> ]?
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-caret-color
  // FIXME: Take the second colour; and support caret-animation, caret-shape and the caret shorthand.
  struct CaretColor : ValueOrKeyword<Color, keywords::Auto>
  {
    using ValueOrKeyword::ValueOrKeyword;
  };
}
