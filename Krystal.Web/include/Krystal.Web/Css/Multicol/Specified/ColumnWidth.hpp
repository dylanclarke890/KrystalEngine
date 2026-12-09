#pragma once

#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'column-width'> = auto | <length [0,∞]>
  // https://www.w3.org/TR/css-multicol-1/#propdef-column-width
  using ColumnWidth = LengthOrAuto;
}
