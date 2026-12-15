#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <line-style> = none | hidden | dotted | dashed | solid | double | groove | ridge | inset | outset
  /// @see https://drafts.csswg.org/css-borders-4/#typedef-line-style
  struct BorderStyle
      : OneOf<keywords::None, keywords::Hidden, keywords::Inset, keywords::Groove, keywords::Outset,
              keywords::Ridge, keywords::Dotted, keywords::Dashed, keywords::Solid, keywords::Double>
  {
    using OneOf::OneOf;
  };
}
