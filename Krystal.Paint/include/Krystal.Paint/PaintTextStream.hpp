#pragma once

#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Paint/GradientSpreadMethod.hpp"

namespace krys
{
  class TextStream;

  TextStream &operator<<(TextStream &ts, BlendMode blendMode) noexcept;

  TextStream &operator<<(TextStream &ts, GradientSpreadMethod spreadMethod) noexcept;
}
