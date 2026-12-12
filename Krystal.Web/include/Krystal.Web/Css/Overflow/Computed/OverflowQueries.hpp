#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether either axis's overflow is `visible`.
  KRYS_NODISCARD bool IsOverflowVisible(const RenderStyle &style) noexcept;
}
