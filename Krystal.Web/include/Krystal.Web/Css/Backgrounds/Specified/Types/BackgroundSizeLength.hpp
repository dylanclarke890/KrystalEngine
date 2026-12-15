#pragma once

#include "Krystal.Web/Css/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief A width or a height of a background, or `auto` for its image's own. `auto` is held as an empty
  /// length, so it takes no more room than a length.
  /// @grammar <length-percentage [0,∞]> | auto
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-size
  struct BackgroundSizeLength : ValueOrKeyword<LengthPercentage<NonNegative>, keywords::Auto>
  {
    using ValueOrKeyword::ValueOrKeyword;
  };
}
