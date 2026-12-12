#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a background is drawn: a visible colour or an image.
  KRYS_NODISCARD bool HasBackground(const RenderStyle &style) noexcept;

  /// @brief Whether a background layer has an image.
  KRYS_NODISCARD bool HasBackgroundImage(const RenderStyle &style) noexcept;
}
