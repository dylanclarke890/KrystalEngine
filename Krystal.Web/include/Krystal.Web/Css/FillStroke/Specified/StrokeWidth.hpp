#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"

namespace krys::web::css::specified
{
  // <'stroke-width'> = <length-percentage [0,∞]> | <number [0,∞]>
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-width
  struct StrokeWidth : StrokeLength<NonNegative>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const StrokeWidth &) const noexcept = default;
  };
}
