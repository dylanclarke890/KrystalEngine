#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/SingleFontFamily.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-family'> = [ <font-family-name> | <generic-family> ]#
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  using FontFamily = CommaSeparated<SmallList<SingleFontFamily, 0>>;
}
