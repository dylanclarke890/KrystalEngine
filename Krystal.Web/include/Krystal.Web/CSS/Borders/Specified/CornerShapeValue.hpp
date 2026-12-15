#pragma once

#include "Krystal.Web/CSS/Borders/Specified/Types/SuperellipseFunction.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <corner-shape-value> = round | scoop | bevel | notch | straight | squircle | <superellipse()>
  /// @see https://drafts.csswg.org/css-borders-4/#typedef-corner-shape-value
  // FIXME: The spec now calls `straight` `square`.
  struct CornerShapeValue : OneOf<keywords::Round, keywords::Scoop, keywords::Bevel, keywords::Notch,
                                  keywords::Straight, keywords::Squircle, SuperellipseFunction>
  {
    using OneOf::OneOf;
  };
}
