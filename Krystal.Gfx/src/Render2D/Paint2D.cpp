#include "Krystal.Gfx/Render2D/Paint2D.hpp"
#include "Krystal.Colour/Colour.hpp"
#include <algorithm>
#include <cmath>

namespace krys::gfx
{
  Paint2D::Paint2D(const Colour &colour, float opacity) noexcept
  {
    if (!colour.IsValid())
    {
      return;
    }
    _colour = colour.ToColourTypeLossy<SRGBA<uint8>>();
    if (opacity >= 1.f)
    {
      return;
    }
    const auto [red, green, blue, alpha] = _colour.Resolved();
    _colour = {red, green, blue,
               static_cast<uint8>(std::lround(static_cast<float>(alpha) * std::clamp(opacity, 0.f, 1.f)))};
  }
}
