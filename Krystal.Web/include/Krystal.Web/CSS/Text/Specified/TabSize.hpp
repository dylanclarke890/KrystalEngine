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
  /// @grammar <'tab-size'> = <number [0,∞]> | <length [0,∞]>
  /// @see https://drafts.csswg.org/css-text-3/#propdef-tab-size
  struct TabSize : NumericVariant<Number<NonNegative>, Length<NonNegative>>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const TabSize &) const noexcept = default;
  };
}
