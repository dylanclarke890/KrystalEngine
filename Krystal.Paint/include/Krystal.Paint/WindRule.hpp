#pragma once

#include "Krystal.Core/Numeric.hpp"

namespace krys
{
  /// @brief Which points a path fills when its contours overlap or nest.
  enum class WindRule : uint8
  {
    /// @brief Inside wherever the contours wind around the point a non-zero number of times.
    NonZero,
    /// @brief Inside wherever a ray from the point crosses the contours an odd number of times.
    EvenOdd,
  };

  consteval WindRule MaxEnumValue(WindRule) noexcept
  {
    return WindRule::EvenOdd;
  }
}
