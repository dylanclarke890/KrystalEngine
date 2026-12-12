#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief As `overscroll-behavior-x`, `overscroll-behavior-y` and their logical properties take it.
  // <'overscroll-behavior-x'> = contain | none | auto
  // https://drafts.csswg.org/css-overscroll-1/#propdef-overscroll-behavior-x
  using OverscrollBehavior = Variant<keywords::Contain, keywords::None, keywords::Auto>;
}
