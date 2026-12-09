#pragma once

#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'column-count'> = auto | <integer [1,∞]>
  // https://www.w3.org/TR/css-multicol-1/#propdef-column-count
  using ColumnCount = CountOrAuto;
}
