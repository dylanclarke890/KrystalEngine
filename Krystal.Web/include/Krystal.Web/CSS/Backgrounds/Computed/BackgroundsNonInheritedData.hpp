#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundLayers.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialBackgroundColor() noexcept
  {
    return keywords::Transparent {};
  }

  /// @brief The computed values of CSS Backgrounds' `background-*` properties, none of which are inherited.
  struct BackgroundsNonInheritedData
  {
    Color BackgroundColor {InitialBackgroundColor()};
    computed::BackgroundLayers BackgroundLayers {keywords::None {}};

    KRYS_NODISCARD bool operator==(const BackgroundsNonInheritedData &) const noexcept = default;
  };
}
