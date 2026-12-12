#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-palette'> = normal | light | dark | <palette-identifier>
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-palette
  using FontPalette = Variant<keywords::Normal, keywords::Light, keywords::Dark, DashedIdentifier>;
}
