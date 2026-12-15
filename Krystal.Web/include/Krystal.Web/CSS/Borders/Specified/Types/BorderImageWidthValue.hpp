#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @brief One edge's value of `border-image-width`. It's a `NumericVariant`, so it takes no more room than
  /// a number.
  /// @note The number is before the length so that 0 is parsed as one.
  /// @grammar <length-percentage [0,∞]> | <number [0,∞]> | auto
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-width
  struct BorderImageWidthValue
      : NumericVariant<keywords::Auto, Number<NonNegative>, LengthPercentage<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const BorderImageWidthValue &) const noexcept = default;
  };
}
