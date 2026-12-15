#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-duration> = auto | <time [0,∞]>
  /// @see https://drafts.csswg.org/css-animations-2/#animation-duration
  struct SingleAnimationDuration : NumericVariant<Time<NonNegative>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const SingleAnimationDuration &) const noexcept = default;
  };
}
