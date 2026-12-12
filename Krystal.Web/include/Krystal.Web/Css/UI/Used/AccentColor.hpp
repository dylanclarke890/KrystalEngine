#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Color/ColorOptions.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::used
{
  /// @brief The used `accent-color`: the colour over the canvas colour, so that it's opaque, or invalid for
  /// `auto`.
  KRYS_NODISCARD Colour AccentColor(const RenderStyle &style, ColorOptions options) noexcept;
}
