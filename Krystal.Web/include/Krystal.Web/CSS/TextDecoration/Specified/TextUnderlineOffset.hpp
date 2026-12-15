#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-underline-offset'> = auto | <length-percentage>
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-offset
  struct TextUnderlineOffset : NumericVariant<LengthPercentage<All>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const TextUnderlineOffset &) const noexcept = default;
  };
}
