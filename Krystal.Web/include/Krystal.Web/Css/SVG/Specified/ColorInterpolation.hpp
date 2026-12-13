#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'color-interpolation'> = auto | sRGB | linearRGB
  // https://svgwg.org/svg2-draft/painting.html#ColorInterpolationProperty
  struct ColorInterpolation : OneOf<keywords::Auto, keywords::SRGB, keywords::LinearRGB>
  {
    using OneOf::OneOf;
  };
}
