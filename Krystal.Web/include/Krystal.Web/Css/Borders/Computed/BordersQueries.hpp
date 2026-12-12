#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a side has a border wide enough to show.
  KRYS_NODISCARD bool HasBorder(const RenderStyle &style) noexcept;

  /// @brief Whether a side has a border that's drawn: a visible style, a width and a colour.
  KRYS_NODISCARD bool HasVisibleBorder(const RenderStyle &style) noexcept;

  /// @brief Whether a border or a border image is drawn.
  KRYS_NODISCARD bool HasVisibleBorderDecoration(const RenderStyle &style) noexcept;

  /// @brief Whether a corner is rounded in both directions.
  KRYS_NODISCARD bool HasBorderRadius(const RenderStyle &style) noexcept;

  /// @brief Whether a corner's radius was set rather than left initial.
  KRYS_NODISCARD bool HasExplicitlySetBorderRadius(const RenderStyle &style) noexcept;

  /// @brief Whether a border image extends beyond the border box.
  KRYS_NODISCARD bool HasBorderImageOutsets(const RenderStyle &style) noexcept;
}
