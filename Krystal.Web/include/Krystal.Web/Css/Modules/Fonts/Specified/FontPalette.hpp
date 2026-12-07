#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'font-palette'> = normal | light | dark | <palette-identifier>
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-palette
  using FontPalette = Variant<keywords::Normal, keywords::Light, keywords::Dark, CustomIdentifier>;
}

namespace krys::web::css
{
  // Instantiated in FontPalette.cpp.
  extern template struct SpecifiedType<specified::FontPalette>;
}
