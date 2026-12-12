#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::used
{
  // Values used at the style's zoom, from and to the unzoomed values the web exposes.

  /// @brief @p value without the zoom, rounding away from zero when zoomed in.
  KRYS_NODISCARD int AdjustForAbsoluteZoom(int value, const RenderStyle &style) noexcept;

  KRYS_NODISCARD float AdjustFloatForAbsoluteZoom(float value, const RenderStyle &style) noexcept;

  KRYS_NODISCARD LayoutUnit AdjustLayoutUnitForAbsoluteZoom(LayoutUnit value,
                                                            const RenderStyle &style) noexcept;

  KRYS_NODISCARD LayoutSize AdjustLayoutSizeForAbsoluteZoom(LayoutSize size,
                                                            const RenderStyle &style) noexcept;

  /// @brief @p value at the zoom.
  KRYS_NODISCARD float ApplyZoom(float value, const RenderStyle &style) noexcept;
}
