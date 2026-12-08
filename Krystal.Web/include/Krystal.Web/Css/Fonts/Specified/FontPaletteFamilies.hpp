#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontFamilies.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  // <'font-family'> = <family-name>#, in @font-palette-values.
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-font-family
  using FontPaletteFamilies = CommaSeparated<SmallList<FontFamilyName, 0>>;
}
