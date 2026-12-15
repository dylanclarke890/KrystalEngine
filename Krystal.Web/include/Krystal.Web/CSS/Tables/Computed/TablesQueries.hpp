#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a table uses the fixed table layout: `table-layout: fixed` with a width that isn't
  /// `auto`.
  /// @see https://drafts.csswg.org/css-tables-3/#fixed-table-layout
  KRYS_NODISCARD bool IsFixedTableLayout(const ComputedStyle &style) noexcept;
}
