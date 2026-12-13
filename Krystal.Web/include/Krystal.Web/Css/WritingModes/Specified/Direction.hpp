#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'direction'> = ltr | rtl
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-direction
  struct Direction : OneOf<keywords::Ltr, keywords::Rtl>
  {
    using OneOf::OneOf;
  };
}
