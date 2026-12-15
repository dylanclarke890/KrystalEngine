#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'shape-image-threshold'> = <number>
  /// @see https://drafts.csswg.org/css-shapes-1/#propdef-shape-image-threshold
  // FIXME: Current spec has this defined as <opacity-value> (e.g. <number> | <percentage>).
  using ShapeImageThreshold = Number<>;
}
