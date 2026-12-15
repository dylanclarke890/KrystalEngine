#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a positioned box takes its inline position from where it would be in flow: both of its
  /// inline-axis insets are `auto`.
  KRYS_NODISCARD bool HasStaticInlinePosition(const ComputedStyle &style, bool horizontal) noexcept;

  /// @brief Whether a positioned box takes its block position from where it would be in flow: both of its
  /// block-axis insets are `auto`.
  KRYS_NODISCARD bool HasStaticBlockPosition(const ComputedStyle &style, bool horizontal) noexcept;
}
