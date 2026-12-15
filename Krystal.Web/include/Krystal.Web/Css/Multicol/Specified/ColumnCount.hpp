#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'column-count'> = auto | <integer [1,∞]>
  // https://drafts.csswg.org/css-multicol-1/#propdef-column-count
  struct ColumnCount : CountOrAuto
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ColumnCount &) const noexcept = default;
  };
}
