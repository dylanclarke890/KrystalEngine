#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Core/Visitor.hpp"

namespace krys
{
  bool Gradient::IsZeroSize() const noexcept
  {
    return SwitchOn(
      Shape, [](const LinearGradient &data)
      { return data.Point0.x == data.Point1.x && data.Point0.y == data.Point1.y; },
      [](const RadialGradient &data)
      {
        return data.Point0.x == data.Point1.x && data.Point0.y == data.Point1.y
               && data.StartRadius == data.EndRadius;
      },
      [](const ConicGradient &) { return false; });
  }
}
