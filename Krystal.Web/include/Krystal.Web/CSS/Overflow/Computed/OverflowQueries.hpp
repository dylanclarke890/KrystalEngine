#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether either axis's overflow is `visible`.
  KRYS_NODISCARD bool IsOverflowVisible(const ComputedStyle &style) noexcept;
}
