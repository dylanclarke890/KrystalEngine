#pragma once

#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <'shape-image-threshold'> = <number>
  // FIXME: Current spec has this defined as <opacity-value> (e.g. <number> | <percentage>).
  // https://www.w3.org/TR/css-shapes/#propdef-shape-image-threshold
  using ShapeImageThreshold = Number<>;
}
