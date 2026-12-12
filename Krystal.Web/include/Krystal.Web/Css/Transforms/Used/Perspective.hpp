#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `perspective`, zoomed, in pixels.
  KRYS_NODISCARD float Perspective(const RenderStyle &style) noexcept;
}
