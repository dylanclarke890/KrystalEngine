#pragma once

#include "Krystal.Web/Css/SVG/Generic/ColorInterpolation.hpp"

namespace krys::web::css::specified
{
  // <'color-interpolation'> = auto | sRGB | linearRGB
  // https://svgwg.org/svg2-draft/painting.html#ColorInterpolationProperty
  using ColorInterpolation = css::ColorInterpolation;
}
