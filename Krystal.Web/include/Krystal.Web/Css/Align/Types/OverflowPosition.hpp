#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief What to do when the aligned box is bigger than its container: align it as asked (`unsafe`), or
  /// keep its start in view (`safe`).
  // <overflow-position> = unsafe | safe
  // https://drafts.csswg.org/css-align/#typedef-overflow-position
  using OverflowPosition = Variant<keywords::Unsafe, keywords::Safe>;
}
