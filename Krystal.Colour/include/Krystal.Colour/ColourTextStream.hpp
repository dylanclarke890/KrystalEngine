#pragma once

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Colour/BlendMode.hpp"
#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Colour/GradientSpreadMethod.hpp"

namespace krys
{
  class TextStream;

  TextStream &operator<<(TextStream &ts, AlphaPremultiplication premultiplication) noexcept;

  TextStream &operator<<(TextStream &ts, BlendMode blendMode) noexcept;

  TextStream &operator<<(TextStream &ts, GradientSpreadMethod spreadMethod) noexcept;

  TextStream &operator<<(TextStream &ts, ColourInterpolationColourSpace interpolationColorSpace) noexcept;

  TextStream &operator<<(TextStream &ts, HueInterpolationMethod hueInterpolationMethod) noexcept;

  TextStream &operator<<(TextStream &ts, const ColourInterpolationMethod &method) noexcept;
}
