#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ force-end | allow-end ]
  struct HangingPunctuationEnd : OneOf<keywords::ForceEnd, keywords::AllowEnd>
  {
    using OneOf::OneOf;
  };
}
