#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `anchors-valid || anchors-visible || no-overflow`.
  struct PositionVisibilityKeywords
      : AnyOf<keywords::AnchorsValid, keywords::AnchorsVisible, keywords::NoOverflow>
  {
    using AnyOf::AnyOf;
  };

  /// @brief When a positioned box is hidden, by its anchor or its overflow.
  // <'position-visibility'> = always | [ anchors-valid || anchors-visible || no-overflow ]
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-visibility
  struct PositionVisibility : OneOf<keywords::Always, PositionVisibilityKeywords>
  {
    using OneOf::OneOf;
  };
}
