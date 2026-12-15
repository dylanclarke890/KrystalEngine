#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  struct FillRule : OneOf<keywords::Nonzero, keywords::Evenodd>
  {
    using OneOf::OneOf;
  };
}
