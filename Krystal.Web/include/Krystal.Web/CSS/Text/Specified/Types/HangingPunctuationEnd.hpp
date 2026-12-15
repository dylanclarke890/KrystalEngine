#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ force-end | allow-end ]
  struct HangingPunctuationEnd : OneOf<keywords::ForceEnd, keywords::AllowEnd>
  {
    using OneOf::OneOf;
  };
}
