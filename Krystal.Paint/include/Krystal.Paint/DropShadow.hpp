#pragma once

#include "Krystal.Colour/ColourTypes.hpp"
#include "Krystal.Maths/Vector.hpp"

namespace krys
{
  /// @brief A shadow cast by fills and strokes: a blurred, offset copy of each shape in one colour, drawn
  /// beneath it.
  struct DropShadow
  {
    /// @brief In the current coordinates, or in target pixels when shadows ignore transforms.
    Vec2f Offset;
    /// @brief Twice the standard deviation of the Gaussian blur, as CSS's shadow blur radius is; 0 for a
    /// sharp shadow.
    float BlurRadius {0.f};
    /// @brief sRGB with straight alpha; multiplied by the alpha of a solid paint.
    SRGBA<uint8> Colour {};
  };
}
