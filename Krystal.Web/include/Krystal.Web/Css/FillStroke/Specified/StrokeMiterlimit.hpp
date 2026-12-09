#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'stroke-miterlimit'> = <number [0,∞]>
  // FIXME: The current spec grammar is `<number [1,∞]>`, though this does not match what SVG specified.
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-miterlimit
  using StrokeMiterlimit = Number<NonNegative>;
}
