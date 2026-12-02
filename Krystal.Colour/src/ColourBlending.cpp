#include "Krystal.Colour/ColourBlending.hpp"
#include "Krystal.Colour/Colour.hpp"

namespace krys
{
  Colour BlendSourceOver(const Colour &backdrop, const Colour &source) noexcept
  {
    if (!backdrop.IsVisible() || source.IsOpaque())
    {
      return source;
    }

    if (!source.IsVisible())
    {
      return backdrop;
    }

    auto [backdropR, backdropG, backdropB, backdropA] = backdrop.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    auto [sourceR, sourceG, sourceB, sourceA] = source.ToColourTypeLossy<SRGBA<uint8>>().Resolved();

    if (!backdropA || sourceA == 255)
    {
      return source;
    }

    if (!sourceA)
    {
      return backdrop;
    }

    int32 d = 0xFF * (backdropA + sourceA) - backdropA * sourceA;
    int32 a = d / 0xFF;
    int32 r = (backdropR * backdropA * (0xFF - sourceA) + 0xFF * sourceA * sourceR) / d;
    int32 g = (backdropG * backdropA * (0xFF - sourceA) + 0xFF * sourceA * sourceG) / d;
    int32 b = (backdropB * backdropA * (0xFF - sourceA) + 0xFF * sourceA * sourceB) / d;

    return CreateFromComponentsClamping<SRGBA<uint8>>(r, g, b, a);
  }
}
