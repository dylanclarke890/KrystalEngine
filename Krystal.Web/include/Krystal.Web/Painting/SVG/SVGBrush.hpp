#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Web/Graphics/Pattern.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web::css::computed
{
  struct SVGPaint;
}

namespace krys::web::layout
{
  struct SVGFragment;
}

namespace krys::web::painting
{
  struct FragmentPaintScope;

  /// @brief A gradient, and what takes its space to the one it's painted in.
  struct SVGGradientBrush
  {
    Ref<web::Gradient> Gradient;
    AffineTransform Transform;
  };

  /// @brief What SVG content is filled or stroked with.
  using SVGBrush = Variant<Colour, SVGGradientBrush, Ref<Pattern>>;

  /// @brief What says how SVG content is filled or stroked.
  struct SVGPaintSource
  {
    const css::ComputedStyle &Style;

    /// @brief Its `fill` or `stroke`.
    const css::computed::SVGPaint &Paint;

    /// @brief The gradient or pattern that refers to, or null if it refers to none that it can use.
    const layout::SVGFragment *Server;

    /// @brief The object bounding box of what it paints.
    RectF Box;
  };

  /// @brief What @p source paints with in the space @p space takes its user space to, or null if it paints
  /// nothing. Where the gradient or pattern it refers to has no effect, its colour is painted instead.
  /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  KRYS_NODISCARD Maybe<SVGBrush> SVGBrushOf(GraphicsContext &context, const SVGPaintSource &source,
                                            const AffineTransform &space, const FragmentPaintScope &scope,
                                            float deviceScaleFactor) noexcept;

  /// @brief Has @p context fill with @p brush, whose space @p space takes to the one @p context is in.
  void SetSVGFill(GraphicsContext &context, const SVGBrush &brush,
                  const AffineTransform &space = {}) noexcept;

  /// @brief Has @p context stroke with @p brush.
  void SetSVGStroke(GraphicsContext &context, const SVGBrush &brush) noexcept;
}
