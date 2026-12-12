#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a positioned box takes its inline position from where it would be in flow: both of its
  /// inline-axis insets are `auto`.
  KRYS_NODISCARD bool HasStaticInlinePosition(const RenderStyle &style, bool horizontal) noexcept;

  /// @brief Whether a positioned box takes its block position from where it would be in flow: both of its
  /// block-axis insets are `auto`.
  KRYS_NODISCARD bool HasStaticBlockPosition(const RenderStyle &style, bool horizontal) noexcept;
}
