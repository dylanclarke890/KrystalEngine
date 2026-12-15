#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'zoom'> = <percentage [0,∞]> | <number [0,∞]>
  /// @see https://drafts.csswg.org/css-viewport-1/#propdef-zoom
  struct Zoom : NumericVariant<Percentage<NonNegative>, Number<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const Zoom &) const noexcept = default;
  };
}
