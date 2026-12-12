#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether text is stroked with a positive width: `stroke-width` was set and may be positive.
  KRYS_NODISCARD bool HasPositiveStrokeWidth(const RenderStyle &style) noexcept;
}
