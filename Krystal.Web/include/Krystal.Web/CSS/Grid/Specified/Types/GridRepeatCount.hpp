#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <integer [1,∞]> | auto-fill | auto-fit
  /// @see https://drafts.csswg.org/css-grid-2/#funcdef-repeat
  struct GridRepeatCount : OneOf<Integer<Positive>, keywords::AutoFill, keywords::AutoFit>
  {
    using OneOf::OneOf;
  };
}
