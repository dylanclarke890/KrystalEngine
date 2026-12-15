#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'rx'/'ry'> = <length-percentage [0,∞]> | auto
  /// @see https://svgwg.org/svg2-draft/geometry.html#RX
  /// @see https://svgwg.org/svg2-draft/geometry.html#RY
  struct SVGRadiusComponent : NumericVariant<LengthPercentage<NonNegative>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const SVGRadiusComponent &) const noexcept = default;
  };
}
