#pragma once

#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class GraphicsContext;
  class MathMLMencloseElement;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::layout
{
  struct MathDrawing;
}

namespace krys::web::painting
{
  /// @brief Paints what a MathML box at @p offset, styled by @p style, draws besides its children: its
  /// operator's or radical's glyphs, and its bar.
  void PaintMathDrawing(GraphicsContext &context, const css::ComputedStyle &style,
                        const layout::MathDrawing &drawing, LayoutPoint offset,
                        float deviceScaleFactor) noexcept;

  /// @brief Paints the notations of @p element, styled by @p style, around its content at @p content.
  /// @see https://www.w3.org/TR/MathML3/chapter3.html#presm.menclose
  void PaintMencloseNotations(GraphicsContext &context, MathMLMencloseElement &element,
                              const css::ComputedStyle &style, const LayoutRect &content) noexcept;

  /// @brief A rectangle around all that @p drawing, of a box styled by @p style, might paint, relative to its
  /// border box.
  /// @note It has room for every notation a `<menclose>` can have, whichever it has.
  KRYS_NODISCARD LayoutRect MathDrawingBounds(const css::ComputedStyle &style,
                                              const layout::MathDrawing &drawing) noexcept;
}
