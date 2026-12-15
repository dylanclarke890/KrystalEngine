#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::used
{
  // Values used at the style's zoom, from and to the unzoomed values the web exposes.

  /// @brief @p value without the zoom, rounding away from zero when zoomed in.
  KRYS_NODISCARD int AdjustForAbsoluteZoom(int value, const ComputedStyle &style) noexcept;

  KRYS_NODISCARD float AdjustFloatForAbsoluteZoom(float value, const ComputedStyle &style) noexcept;

  KRYS_NODISCARD LayoutUnit AdjustLayoutUnitForAbsoluteZoom(LayoutUnit value,
                                                            const ComputedStyle &style) noexcept;

  KRYS_NODISCARD LayoutSize AdjustLayoutSizeForAbsoluteZoom(LayoutSize size,
                                                            const ComputedStyle &style) noexcept;

  /// @brief @p value at the zoom.
  KRYS_NODISCARD float ApplyZoom(float value, const ComputedStyle &style) noexcept;
}
