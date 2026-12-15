#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/Internals/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'stroke-width'> = <length-percentage [0,∞]> | <number [0,∞]>
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeWidthProperty
  // FIXME: Support fill-stroke-3's additions: layered fill and stroke images and their origin, position,
  // size and repeat, stroke-align, fill-break and stroke-break, its stroke-linejoin keywords, and
  // stroke-dash-corner and stroke-dash-justify.
  struct StrokeWidth : StrokeLength<NonNegative>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const StrokeWidth &) const noexcept = default;
  };
}
