#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/SVG/Computed/ColorInterpolation.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr ColorInterpolation InitialColorInterpolationFilters() noexcept
  {
    return ColorInterpolation::LinearRGB;
  }

  /// @brief The computed values of Filter Effects' inherited properties.
  struct FilterEffectsInheritedData
  {
    ColorInterpolation ColorInterpolationFilters {InitialColorInterpolationFilters()};

    KRYS_NODISCARD bool operator==(const FilterEffectsInheritedData &) const noexcept = default;
  };
}
