#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Values/Specified/SharedNumbers.hpp"

namespace krys::web::css::specified
{
  // <'column-width'> = auto | <length [0,∞]>
  // https://www.w3.org/TR/css-multicol-1/#propdef-column-width
  struct ColumnWidth : LengthOrAuto
  {
    using NumericVariant::NumericVariant;

    KRYS_NODISCARD bool operator==(const ColumnWidth &) const noexcept = default;
  };
}
