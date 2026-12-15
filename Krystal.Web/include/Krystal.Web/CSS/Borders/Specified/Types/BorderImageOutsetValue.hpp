#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @brief One edge's value of `border-image-outset`. It's a `NumericVariant`, so it takes no more room than
  /// a number.
  /// @note The number is before the length so that 0 is parsed as one.
  /// @grammar <length [0,∞]> | <number [0,∞]>
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-outset
  struct BorderImageOutsetValue : NumericVariant<Number<NonNegative>, Length<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const BorderImageOutsetValue &) const noexcept = default;
  };
}
