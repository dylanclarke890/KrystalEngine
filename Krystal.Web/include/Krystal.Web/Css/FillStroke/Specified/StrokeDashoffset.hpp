#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"

namespace krys::web::css::specified
{
  // <'stroke-dashoffset'> = <length-percentage> | <number>
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dashoffset
  struct StrokeDashoffset : StrokeLength<All>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const StrokeDashoffset &) const noexcept = default;
  };
}
