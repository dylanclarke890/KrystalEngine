#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontFamily.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-family'> = <family-name>#, in @font-palette-values.
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-font-family
  using FontPaletteFamilies = CommaSeparated<SmallList<FontFamilyName, 0>>;
}
