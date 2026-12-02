#include "Krystal.Paint/Gradient.hpp"
#include "Krystal.Core/Visitor.hpp"

namespace krys
{
  bool Gradient::IsZeroSize() const noexcept
  {
    return SwitchOn(
      Shape, [](const LinearGradient &data) { return data.Point0 == data.Point1; },
      [](const RadialGradient &data)
      { return data.Point0 == data.Point1 && data.StartRadius == data.EndRadius; },
      [](const ConicGradient &) { return false; });
  }
}
