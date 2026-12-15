#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <single-animation-iteration-count> = infinite | <number [0,∞]>
  /// @see https://drafts.csswg.org/css-animations-1/#typedef-single-animation-iteration-count
  struct SingleAnimationIterationCount : NumericVariant<Number<NonNegative>, keywords::Infinite>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const SingleAnimationIterationCount &) const noexcept = default;
  };
}
