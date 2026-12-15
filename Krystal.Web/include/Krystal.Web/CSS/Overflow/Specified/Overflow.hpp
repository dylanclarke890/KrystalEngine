#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief As `overflow-x`, `overflow-y`, `overflow-inline` and `overflow-block` take it.
  /// @grammar <'overflow-x'> = visible | hidden | clip | scroll | auto
  /// @see https://drafts.csswg.org/css-overflow-3/#propdef-overflow-x
  // FIXME: Support overflow-clip-margin, `<visual-box> || <length>`, and css-overflow-4's per-side
  // longhands and -inline and -block shorthands; and css-overflow-5's scroll-target-group,
  // scroll-marker-group and scroll-axis-lock.
  struct Overflow
      : OneOf<keywords::Visible, keywords::Hidden, keywords::Clip, keywords::Scroll, keywords::Auto>
  {
    using OneOf::OneOf;
  };
}
