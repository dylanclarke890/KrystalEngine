#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'block-step-size'> = none | <length [0,∞]>
  // https://www.w3.org/TR/css-rhythm-1/#propdef-block-step-size
  struct BlockStepSize : LengthOrNone
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const BlockStepSize &) const noexcept = default;
  };
}
