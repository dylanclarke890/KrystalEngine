#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'direction'> = ltr | rtl
  /// @see https://drafts.csswg.org/css-writing-modes-4/#propdef-direction
  struct Direction : OneOf<keywords::Ltr, keywords::Rtl>
  {
    using OneOf::OneOf;
  };
}
