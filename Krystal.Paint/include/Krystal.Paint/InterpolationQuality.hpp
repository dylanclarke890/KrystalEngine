#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys
{
  /// @brief How smoothly an image is sampled when it's drawn scaled, as canvas's `imageSmoothingQuality` and
  /// CSS's `image-rendering` ask. A renderer may treat the qualities that interpolate alike.
  enum class InterpolationQuality : uint8
  {
    /// @brief The renderer's usual smoothing; for an image drawn with a context, the context's quality.
    // FIXME: Remove Default: what it means depends on the caller, and it can't track where images come from.
    Default,
    /// @brief The nearest pixel, unsmoothed.
    DoNotInterpolate,
    Low,
    Medium,
    High,
  };

  consteval InterpolationQuality MaxEnumValue(InterpolationQuality) noexcept
  {
    return InterpolationQuality::High;
  }
}
