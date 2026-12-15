#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `ideograph-alpha || ideograph-numeric`.
  struct TextAutospaceKeywords : AnyOf<keywords::IdeographAlpha, keywords::IdeographNumeric>
  {
    using AnyOf::AnyOf;
  };
}
