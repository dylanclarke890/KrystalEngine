#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a mask layer has an image or a mask border is drawn.
  KRYS_NODISCARD bool HasMask(const RenderStyle &style) noexcept;

  /// @brief Whether a mask layer has an image.
  KRYS_NODISCARD bool HasPositionedMask(const RenderStyle &style) noexcept;
}
