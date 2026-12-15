#pragma once

#include "Krystal.Web/CSS/Text/Specified/Types/HangingPunctuationEnd.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `first || [ force-end | allow-end ] || last`.
  struct HangingPunctuationKeywords : AnyOf<keywords::First, HangingPunctuationEnd, keywords::Last>
  {
    using AnyOf::AnyOf;
  };
}
