#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether `contain-intrinsic-width` or `contain-intrinsic-height` remembers the last size (`auto`).
  KRYS_NODISCARD bool HasAutoLengthContainIntrinsicSize(const RenderStyle &style) noexcept;
}
