#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  /// @brief Whether a side has a border wide enough to show.
  KRYS_NODISCARD bool HasBorder(const ComputedStyle &style) noexcept;

  /// @brief Whether a side has a border that's drawn: a visible style, a width and a colour.
  KRYS_NODISCARD bool HasVisibleBorder(const ComputedStyle &style) noexcept;

  /// @brief Whether a border or a border image is drawn.
  KRYS_NODISCARD bool HasVisibleBorderDecoration(const ComputedStyle &style) noexcept;

  /// @brief Whether a corner is rounded in both directions.
  KRYS_NODISCARD bool HasBorderRadius(const ComputedStyle &style) noexcept;

  /// @brief Whether a corner's radius was set rather than left initial.
  KRYS_NODISCARD bool HasExplicitlySetBorderRadius(const ComputedStyle &style) noexcept;

  /// @brief Whether a border image extends beyond the border box.
  KRYS_NODISCARD bool HasBorderImageOutsets(const ComputedStyle &style) noexcept;
}
