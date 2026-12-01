#include "Krystal.Paint/Gradient2D.hpp"
#include "Krystal.Core/Visitor.hpp"

namespace krys
{
  bool Gradient2D::IsZeroSize() const noexcept
  {
    return SwitchOn(
      Shape, [](const LinearGradient2D &data)
      { return data.Point0.x == data.Point1.x && data.Point0.y == data.Point1.y; },
      [](const RadialGradient2D &data)
      {
        return data.Point0.x == data.Point1.x && data.Point0.y == data.Point1.y
               && data.StartRadius == data.EndRadius;
      },
      [](const ConicGradient2D &) { return false; });
  }
}
