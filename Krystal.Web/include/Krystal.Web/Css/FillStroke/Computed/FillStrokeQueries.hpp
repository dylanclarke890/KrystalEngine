#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether text is stroked with a positive width: `stroke-width` was set and may be positive.
  KRYS_NODISCARD bool HasPositiveStrokeWidth(const ComputedStyle &style) noexcept;
}
