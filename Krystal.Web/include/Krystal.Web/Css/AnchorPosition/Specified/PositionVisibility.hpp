#pragma once

#include "Krystal.Web/Css/AnchorPosition/Specified/Types/PositionVisibilityKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief When a positioned box is hidden, by its anchor or its overflow.
  /// @grammar <'position-visibility'> = always | [ anchor-valid || anchor-visible || no-overflow ]
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-visibility
  // FIXME: The spec's keywords are `anchor-valid` and `anchor-visible`; these are Chrome's `anchors-` ones.
  struct PositionVisibility : OneOf<keywords::Always, PositionVisibilityKeywords>
  {
    using OneOf::OneOf;
  };
}
