#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief How far the outline reaches beyond the border box: its width plus its offset, at least 0.
  KRYS_NODISCARD float OutlineSize(const ComputedStyle &style) noexcept;

  /// @brief Whether an outline is drawn beyond the border box, adding to the visual overflow.
  KRYS_NODISCARD bool HasOutlineInVisualOverflow(const ComputedStyle &style) noexcept;
}
