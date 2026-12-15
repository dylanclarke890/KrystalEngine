#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief What to do when the aligned box is bigger than its container: align it as asked (`unsafe`), or
  /// keep its start in view (`safe`).
  /// @grammar <overflow-position> = unsafe | safe
  /// @see https://drafts.csswg.org/css-align/#typedef-overflow-position
  struct OverflowPosition : OneOf<keywords::Unsafe, keywords::Safe>
  {
    using OneOf::OneOf;
  };
}
