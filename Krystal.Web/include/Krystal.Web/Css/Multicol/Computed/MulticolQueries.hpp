#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether `column-count` or `column-width` isn't `auto`, making the box a multi-column container.
  KRYS_NODISCARD bool SpecifiesColumns(const RenderStyle &style) noexcept;

  /// @brief Whether the column rule's colour is known to be transparent.
  KRYS_NODISCARD bool ColumnRuleIsTransparent(const RenderStyle &style) noexcept;
}
