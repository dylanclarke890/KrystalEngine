#pragma once

#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::layout
{
  class SVGRootFragment;
}

namespace krys::web::painting
{
  /// @brief Paints @p svg, the content of an outermost `<svg>` whose border and content boxes are @p
  /// borderBox and @p contentBox, clipped to the content box, its viewport, in the axes its overflow isn't
  /// visible in.
  /// @see https://svgwg.org/svg2-draft/render.html#PaintersModel
  void PaintSVG(GraphicsContext &context, const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                const LayoutRect &contentBox, float deviceScaleFactor) noexcept;

  /// @brief A rectangle around everything PaintSVG() paints.
  KRYS_NODISCARD LayoutRect SVGPaintedBounds(const layout::SVGRootFragment &svg, const LayoutRect &borderBox,
                                             const LayoutRect &contentBox) noexcept;
}
