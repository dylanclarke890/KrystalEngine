#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether `contain-intrinsic-width` or `contain-intrinsic-height` remembers the last size (`auto`).
  KRYS_NODISCARD bool HasAutoLengthContainIntrinsicSize(const ComputedStyle &style) noexcept;
}
