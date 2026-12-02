#include "Krystal.Booey/Render2DConversions.hpp"
#include "Krystal.Web/Graphics/Gradient.hpp"
#include <cmath>

namespace krys::boo
{
  SRGBA<uint8> ToColour(const Colour &color, float alpha) noexcept
  {
    if (!color.IsValid())
    {
      return {};
    }
    const auto colour = color.ToColourTypeLossy<SRGBA<uint8>>();
    if (alpha >= 1.f)
    {
      return colour;
    }
    const auto [red, green, blue, opacity] = colour.Resolved();
    return {red, green, blue,
            static_cast<uint8>(std::lround(static_cast<float>(opacity) * std::max(alpha, 0.f)))};
  }
}
