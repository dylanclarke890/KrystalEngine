#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys
{
  class Colour;

  /// @brief Composites @p source over @p backdrop with Porter-Duff's source-over, in 8-bit sRGB (lossily
  /// converting both first, unless one of them decides the result alone).
  KRYS_NODISCARD Colour BlendSourceOver(const Colour &backdrop, const Colour &source) noexcept;
}
