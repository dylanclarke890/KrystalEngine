#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/UI/Computed/Appearance.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of CSS Basic User Interface's properties.
  struct UINonInheritedData
  {
    /// @brief `appearance`, once the theme and the style adjuster have worked out what the box is drawn as.
    computed::Appearance Appearance {computed::InitialAppearance()};

    KRYS_NODISCARD bool operator==(const UINonInheritedData &) const noexcept = default;
  };
}
