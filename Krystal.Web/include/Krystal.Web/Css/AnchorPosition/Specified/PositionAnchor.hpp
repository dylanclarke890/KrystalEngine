#pragma once

#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The anchor a positioned box uses by default.
  // <'position-anchor'> = auto | <anchor-name>, where <anchor-name> = <dashed-ident>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-anchor
  struct PositionAnchor : OneOf<keywords::Auto, DashedIdentifier>
  {
    using OneOf::OneOf;
  };
}
