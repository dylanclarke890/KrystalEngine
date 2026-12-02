#pragma once

#include "Krystal.Colour/ColourSpace.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys
{
  /// @brief The colour space an image's pixels are in.
  enum class DestinationColourSpace : uint8
  {
    SRGB,
    LinearSRGB,
    DisplayP3,
  };

  consteval DestinationColourSpace MaxEnumValue(DestinationColourSpace) noexcept
  {
    return DestinationColourSpace::DisplayP3;
  }

  /// @brief The colour space of @p space's pixels, for converting colours into it.
  KRYS_NODISCARD constexpr ColourSpace ToColourSpace(DestinationColourSpace space) noexcept
  {
    switch (space)
    {
      case DestinationColourSpace::SRGB:       return ColourSpace::SRGB;
      case DestinationColourSpace::LinearSRGB: return ColourSpace::LinearSRGB;
      case DestinationColourSpace::DisplayP3:  return ColourSpace::DisplayP3;
    }
    return ColourSpace::SRGB;
  }
}
