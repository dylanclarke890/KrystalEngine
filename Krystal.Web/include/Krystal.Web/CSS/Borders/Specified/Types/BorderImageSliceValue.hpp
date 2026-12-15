#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @brief One edge's value of `border-image-slice`. It's a `NumericVariant`, so it takes no more room than
  /// a number.
  /// @grammar <number [0,∞]> | <percentage [0,∞]>
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-slice
  struct BorderImageSliceValue : NumericVariant<Number<NonNegative>, Percentage<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const BorderImageSliceValue &) const noexcept = default;
  };
}
