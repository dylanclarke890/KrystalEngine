#pragma once

#include "Krystal.Web/Css/Fonts/Specified/Types/EastAsianVariantValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/EastAsianWidthValues.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `<east-asian-variant-values> || <east-asian-width-values> || ruby`.
  struct FontVariantEastAsianKeywords : AnyOf<EastAsianVariantValues, EastAsianWidthValues, keywords::Ruby>
  {
    using AnyOf::AnyOf;
  };
}
