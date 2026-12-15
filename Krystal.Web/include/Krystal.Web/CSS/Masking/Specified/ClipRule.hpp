#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'clip-rule'> = nonzero | evenodd
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-clip-rule
  struct ClipRule : OneOf<keywords::Nonzero, keywords::Evenodd>
  {
    using OneOf::OneOf;
  };
}
