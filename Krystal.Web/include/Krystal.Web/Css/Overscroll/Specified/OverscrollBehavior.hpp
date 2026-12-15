#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief As `overscroll-behavior-x`, `overscroll-behavior-y` and their logical properties take it.
  /// @grammar <'overscroll-behavior-x'> = contain | none | auto | chain
  /// @see https://drafts.csswg.org/css-overscroll-1/#propdef-overscroll-behavior-x
  // FIXME: Take `chain`.
  struct OverscrollBehavior : OneOf<keywords::Contain, keywords::None, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
