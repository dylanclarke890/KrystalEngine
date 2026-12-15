#pragma once

#include "Krystal.Web/CSS/Fonts/Specified/Types/EastAsianVariantValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/EastAsianWidthValues.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `<east-asian-variant-values> || <east-asian-width-values> || ruby`.
  struct FontVariantEastAsianKeywords : AnyOf<EastAsianVariantValues, EastAsianWidthValues, keywords::Ruby>
  {
    using AnyOf::AnyOf;
  };
}
