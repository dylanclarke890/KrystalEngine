#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <single-animation-duration> = auto | <time [0,∞]>
  // https://drafts.csswg.org/css-animations-2/#animation-duration
  struct SingleAnimationDuration : NumericVariant<Time<NonNegative>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const SingleAnimationDuration &) const noexcept = default;
  };
}
