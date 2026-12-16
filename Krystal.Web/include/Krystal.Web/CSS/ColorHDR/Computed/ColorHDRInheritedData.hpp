#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ColorHDR/Computed/DynamicRangeLimit.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Color HDR's properties, all of which are inherited.
  struct ColorHDRInheritedData
  {
    computed::DynamicRangeLimit DynamicRangeLimit {InitialDynamicRangeLimit()};

    KRYS_NODISCARD bool operator==(const ColorHDRInheritedData &) const noexcept = default;
  };
}
