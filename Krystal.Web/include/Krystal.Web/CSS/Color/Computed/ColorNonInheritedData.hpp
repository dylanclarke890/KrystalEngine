#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Color's properties that aren't inherited. `color` is in
  /// `InheritedData`.
  struct ColorNonInheritedData
  {
    computed::Opacity Opacity {InitialOpacity()};

    KRYS_NODISCARD bool operator==(const ColorNonInheritedData &) const noexcept = default;
  };
}
