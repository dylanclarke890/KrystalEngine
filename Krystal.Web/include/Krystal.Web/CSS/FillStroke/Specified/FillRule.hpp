#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  struct FillRule : OneOf<keywords::Nonzero, keywords::Evenodd>
  {
    using OneOf::OneOf;
  };
}
