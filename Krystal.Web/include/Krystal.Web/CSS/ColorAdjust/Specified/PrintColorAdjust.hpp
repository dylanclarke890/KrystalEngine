#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'print-color-adjust'> = economy | exact
  /// @see https://drafts.csswg.org/css-color-adjust-1/#propdef-print-color-adjust
  struct PrintColorAdjust : OneOf<keywords::Economy, keywords::Exact>
  {
    using OneOf::OneOf;
  };
}
