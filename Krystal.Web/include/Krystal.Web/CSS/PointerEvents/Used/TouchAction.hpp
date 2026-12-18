#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  /// @brief The touch behaviours allowed on the element: those that its own `touch-action` and its
  /// ancestors' all allow, up to the nearest one that scrolls.
  /// @see https://w3c.github.io/pointerevents/#determining-supported-direct-manipulation-behavior
  KRYS_NODISCARD computed::TouchAction TouchAction(const ComputedStyle &style,
                                                   const ComputedStyle &parentStyle) noexcept;
}
