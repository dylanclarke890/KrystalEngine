#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'line-height'> = normal | <number [0,∞]> | <length-percentage [0,∞]>
  /// @see https://drafts.csswg.org/css-inline-3/#propdef-line-height
  struct LineHeight : NumericVariant<keywords::Normal, Number<NonNegative>, LengthPercentage<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const LineHeight &) const noexcept = default;
  };
}
