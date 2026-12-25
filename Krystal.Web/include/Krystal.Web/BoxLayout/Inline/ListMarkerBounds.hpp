#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::layout
{
  /// @brief Whether a list marker in @p style is a bullet, drawn rather than its text.
  KRYS_NODISCARD bool IsBulletMarker(const css::ComputedStyle &style) noexcept;

  /// @brief How far a list marker's line reaches above and below its baseline for @p text in @p style:
  /// its primary font's ascent and descent with half the leading each, or with `line-height: normal`, the
  /// largest of those of the fonts the text uses that are taller than the primary one, as the render
  /// tree's markers measure them.
  KRYS_NODISCARD Pair<float, float> ListMarkerLayoutBounds(const css::ComputedStyle &style,
                                                           utf8_stringview text) noexcept;
}
