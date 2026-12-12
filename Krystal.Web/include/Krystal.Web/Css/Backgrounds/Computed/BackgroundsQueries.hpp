#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a background is drawn: a visible colour or an image.
  KRYS_NODISCARD bool HasBackground(const ComputedStyle &style) noexcept;

  /// @brief Whether a background layer has an image.
  KRYS_NODISCARD bool HasBackgroundImage(const ComputedStyle &style) noexcept;
}
