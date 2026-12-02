#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"

namespace krys
{
  /// @brief The radius of each corner of a rounded rectangle, in pixels.
  struct CornerRadii
  {
    float TopLeft {0.f};
    float TopRight {0.f};
    float BottomRight {0.f};
    float BottomLeft {0.f};

    constexpr bool operator==(const CornerRadii &) const noexcept = default;

    /// @brief The same radius on every corner.
    KRYS_NODISCARD constexpr static CornerRadii Uniform(float radius) noexcept
    {
      return {radius, radius, radius, radius};
    }
  };

  /// @brief A rectangle with circular corners.
  struct RoundedRect
  {
    RectF Rect {};
    CornerRadii Radii {};

    constexpr bool operator==(const RoundedRect &) const noexcept = default;
  };
}
