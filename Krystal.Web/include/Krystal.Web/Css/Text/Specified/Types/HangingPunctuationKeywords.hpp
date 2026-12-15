#pragma once

#include "Krystal.Web/Css/Text/Specified/Types/HangingPunctuationEnd.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `first || [ force-end | allow-end ] || last`.
  struct HangingPunctuationKeywords : AnyOf<keywords::First, HangingPunctuationEnd, keywords::Last>
  {
    using AnyOf::AnyOf;
  };
}
