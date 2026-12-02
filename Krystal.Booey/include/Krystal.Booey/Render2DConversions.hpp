#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Gfx/Render2D/AffineTransformFloats.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"
#include "Krystal.Web/Graphics/GraphicsTypes.hpp"

namespace krys::web
{
  class Gradient;
}

namespace krys::boo
{
  KRYS_NODISCARD constexpr Vec2f ToVec2f(const PointF &point) noexcept
  {
    return {point.X(), point.Y()};
  }
}
