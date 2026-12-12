#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether the vertical scrollbar goes on the left: when the inline or block direction runs from the
  /// right.
  KRYS_NODISCARD bool ShouldPlaceVerticalScrollbarOnLeft(const RenderStyle &style) noexcept;
}
