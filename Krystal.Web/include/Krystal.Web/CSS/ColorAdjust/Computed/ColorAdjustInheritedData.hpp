#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/ColorScheme.hpp"
#include "Krystal.Web/CSS/ColorAdjust/Computed/PrintColorAdjust.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Color Adjustment's properties, all of which are inherited.
  struct ColorAdjustInheritedData
  {
    computed::ColorScheme ColorScheme {InitialColorScheme()};
    computed::PrintColorAdjust PrintColorAdjust {InitialPrintColorAdjust()};

    KRYS_NODISCARD bool operator==(const ColorAdjustInheritedData &) const noexcept = default;
  };
}
