#pragma once

#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  enum class BleedAvoidance : uint8
  {
    None,
    ShrinkBackground,
    UseTransparencyLayer,
    BackgroundOverBorder,
  };
}
