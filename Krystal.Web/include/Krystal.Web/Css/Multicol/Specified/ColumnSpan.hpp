#pragma once

#include "Krystal.Web/Css/Multicol/Generic/ColumnSpan.hpp"

namespace krys::web::css::specified
{
  // <'column-span'> = none | <integer [1,∞]> | all | auto
  // https://drafts.csswg.org/css-multicol-1/#propdef-column-span
  using ColumnSpan = css::ColumnSpan;
}
