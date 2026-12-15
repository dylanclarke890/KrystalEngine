#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <angle [-90deg,90deg]>
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-style
  using FontObliqueAngle = Angle<NumericRange {-90, 90}>;
}
