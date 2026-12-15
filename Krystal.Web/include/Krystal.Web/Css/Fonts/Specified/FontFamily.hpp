#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/SingleFontFamily.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  // <'font-family'> = [ <font-family-name> | <generic-family> ]#
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-family
  using FontFamily = CommaSeparated<SmallList<SingleFontFamily, 0>>;
}
