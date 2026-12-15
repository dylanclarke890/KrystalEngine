#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'direction'> = ltr | rtl
  /// @see https://drafts.csswg.org/css-writing-modes-4/#propdef-direction
  struct Direction : OneOf<keywords::Ltr, keywords::Rtl>
  {
    using OneOf::OneOf;
  };
}
