#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialFloodColor() noexcept
  {
    return keywords::Black {};
  }

  KRYS_NODISCARD constexpr Opacity InitialFloodOpacity() noexcept
  {
    using namespace css::literals;
    return 1_css_number;
  }

  KRYS_NODISCARD inline Color InitialLightingColor() noexcept
  {
    return keywords::White {};
  }

  /// @brief The computed values of Filter Effects' properties that aren't inherited.
  struct FilterEffectsNonInheritedData
  {
    computed::Filter Filter {InitialFilter()};
    computed::Filter BackdropFilter {InitialBackdropFilter()};
    Color FloodColor {InitialFloodColor()};
    Opacity FloodOpacity {InitialFloodOpacity()};
    Color LightingColor {InitialLightingColor()};

    KRYS_NODISCARD bool operator==(const FilterEffectsNonInheritedData &) const noexcept = default;
  };
}
