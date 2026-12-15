#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-palette'> = normal | light | dark | <palette-identifier>
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-palette
  struct FontPalette : OneOf<keywords::Normal, keywords::Light, keywords::Dark, DashedIdentifier>
  {
    using OneOf::OneOf;
  };
}
