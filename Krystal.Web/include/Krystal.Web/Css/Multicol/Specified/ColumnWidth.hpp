#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'column-width'> = auto | <length [0,∞]>
  /// @see https://drafts.csswg.org/css-multicol-1/#propdef-column-width
  // FIXME: Support css-multicol-2's column-height, `auto | <length [0,∞]>`, and column-wrap,
  // `auto | nowrap | wrap`, and the columns shorthand's `/ <'column-height'>`.
  struct ColumnWidth : NumericVariant<Length<NonNegative>, keywords::Auto>
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ColumnWidth &) const noexcept = default;
  };
}
