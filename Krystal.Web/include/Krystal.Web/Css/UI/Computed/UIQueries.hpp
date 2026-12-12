#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether an outline is drawn: a style other than `none`, and a positive width.
  KRYS_NODISCARD bool HasOutline(const ComputedStyle &style) noexcept;
}
