#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-orientation'> = mixed | upright | sideways
  // https://drafts.csswg.org/css-writing-modes-4/#propdef-text-orientation
  struct TextOrientation : OneOf<keywords::Sideways, keywords::Mixed, keywords::Upright>
  {
    using OneOf::OneOf;
  };
}
