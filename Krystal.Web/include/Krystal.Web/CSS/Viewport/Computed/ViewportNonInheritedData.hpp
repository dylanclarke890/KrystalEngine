#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Viewport's properties, none of which are inherited.
  struct ViewportNonInheritedData
  {
    computed::Zoom Zoom {InitialZoom()};

    KRYS_NODISCARD bool operator==(const ViewportNonInheritedData &) const noexcept = default;
  };
}
