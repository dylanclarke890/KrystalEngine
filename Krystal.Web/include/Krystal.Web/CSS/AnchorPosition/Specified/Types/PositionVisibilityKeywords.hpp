#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `anchors-valid || anchors-visible || no-overflow`.
  struct PositionVisibilityKeywords
      : AnyOf<keywords::AnchorsValid, keywords::AnchorsVisible, keywords::NoOverflow>
  {
    using AnyOf::AnyOf;
  };
}
