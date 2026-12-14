#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'rx'/'ry'> = <length-percentage [0,∞]> | auto
  // https://svgwg.org/svg2-draft/geometry.html#RX
  // https://svgwg.org/svg2-draft/geometry.html#RY
  struct SVGRadiusComponent : LengthPercentageOrAuto<NonNegative>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const SVGRadiusComponent &) const noexcept = default;
  };
}
