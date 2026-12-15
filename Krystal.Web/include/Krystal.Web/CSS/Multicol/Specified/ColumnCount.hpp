#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'column-count'> = auto | <integer [1,∞]>
  /// @see https://drafts.csswg.org/css-multicol-1/#propdef-column-count
  struct ColumnCount : NumericVariant<Integer<Positive>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ColumnCount &) const noexcept = default;
  };
}
