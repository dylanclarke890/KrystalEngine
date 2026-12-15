#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'column-count'> = auto | <integer [1,∞]>
  // https://drafts.csswg.org/css-multicol-1/#propdef-column-count
  struct ColumnCount : NumericVariant<Integer<Positive>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ColumnCount &) const noexcept = default;
  };
}
