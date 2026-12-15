#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/Internals/StrokeLength.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'stroke-dashoffset'> = <length-percentage> | <number>
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeDashoffsetProperty
  struct StrokeDashoffset : StrokeLength<All>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const StrokeDashoffset &) const noexcept = default;
  };
}
