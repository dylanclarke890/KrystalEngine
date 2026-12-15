#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-padding-*'> = auto | <length-percentage [0,∞]>
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#padding-longhands-physical
  struct ScrollPaddingEdge : NumericVariant<LengthPercentage<NonNegative>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ScrollPaddingEdge &) const noexcept = default;
  };
}
