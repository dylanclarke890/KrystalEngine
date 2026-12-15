#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'block-step-size'> = none | <length [0,∞]>
  /// @see https://drafts.csswg.org/css-rhythm-1/#propdef-block-step-size
  // FIXME: Support line-height-step, `<length [0,∞]>`.
  struct BlockStepSize : NumericVariant<Length<NonNegative>, keywords::None>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const BlockStepSize &) const noexcept = default;
  };
}
