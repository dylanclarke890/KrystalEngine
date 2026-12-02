#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Gfx/Render2D/AffineTransformFloats.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Paint/Path.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"

namespace krys::web
{
  class Gradient;
  class Path;
}

namespace krys::boo
{
  KRYS_NODISCARD constexpr Vec2f ToVec2f(const PointF &point) noexcept
  {
    return {point.X(), point.Y()};
  }

  /// @brief A colour as Render2D paints it: 8-bit sRGB with straight alpha, multiplied by @p alpha. Colours
  /// in other spaces are converted, clamping to sRGB's gamut; an invalid colour is transparent.
  KRYS_NODISCARD SRGBA<uint8> ToColour(const Colour &color, float alpha = 1.f) noexcept;

  /// @brief A path's segments as a `Path`: arcs, ellipses and rounded rects become curves.
  KRYS_NODISCARD Path ToPath(const web::Path &path) noexcept;

  /// @brief A gradient as Render2D paints it, its stops' alpha multiplied by @p alpha.
  KRYS_NODISCARD Gradient ToGradient(const web::Gradient &gradient, float alpha = 1.f) noexcept;
}
