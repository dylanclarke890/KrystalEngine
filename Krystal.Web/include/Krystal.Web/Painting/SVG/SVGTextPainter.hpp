#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::layout
{
  struct SVGFragment;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;
  enum class SVGInnerOutlines : bool;

  /// @brief Paints the text in @p fragment, a `<text>`'s or that of an element in one, in the `<text>`'s user
  /// space: each of its chunks as one, but for the elements in it that are painted as groups.
  /// @see https://svgwg.org/svg2-draft/text.html#TextRenderingOrder
  void PaintSVGText(GraphicsContext &context, const layout::SVGFragment &fragment,
                    const FragmentPaintScope &scope, float deviceScaleFactor) noexcept;

  /// @brief A rectangle around everything PaintSVGText() paints.
  KRYS_NODISCARD RectF SVGTextInkBounds(const layout::SVGFragment &fragment, const FragmentPaintScope &scope,
                                        float deviceScaleFactor, SVGInnerOutlines outlines) noexcept;

  /// @brief Fills the glyphs and line decorations in @p fragment, a `<text>`'s or that of an element in one,
  /// black, as a `<clipPath>` that it's in clips to them.
  /// @see https://drafts.csswg.org/css-masking-1/#ClipPathElement
  void FillSVGTextClip(GraphicsContext &context, const layout::SVGFragment &fragment) noexcept;

  /// @brief A rectangle around everything FillSVGTextClip() fills.
  KRYS_NODISCARD RectF SVGTextClipBounds(const layout::SVGFragment &fragment) noexcept;
}
