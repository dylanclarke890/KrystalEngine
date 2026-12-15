#pragma once

#include "Krystal.Web/CSS/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The anchor a positioned box uses by default.
  /// @grammar <'position-anchor'> = normal | none | auto | <anchor-name> | match-parent
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-anchor
  // FIXME: Take `normal`, `none` and `match-parent`.
  struct PositionAnchor : OneOf<keywords::Auto, DashedIdentifier>
  {
    using OneOf::OneOf;
  };
}
