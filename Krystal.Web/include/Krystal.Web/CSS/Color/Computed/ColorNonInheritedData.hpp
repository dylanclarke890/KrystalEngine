#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Opacity.hpp"

namespace krys::web::css::computed
{
  struct ColorNonInheritedData
  {
    computed::Opacity Opacity {InitialOpacity()};

    KRYS_NODISCARD bool operator==(const ColorNonInheritedData &) const noexcept = default;
  };
}
