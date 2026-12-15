#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <'stroke-miterlimit'> = <number [0,∞]>
  // SVG 2 rejects only negative limits; fill-stroke-3 rejects limits below 1.
  // https://svgwg.org/svg2-draft/painting.html#StrokeMiterlimitProperty
  using StrokeMiterlimit = Number<NonNegative>;
}
