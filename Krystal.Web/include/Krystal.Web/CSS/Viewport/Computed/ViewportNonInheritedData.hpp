#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Viewport/Computed/Zoom.hpp"

namespace krys::web::css::computed
{
  struct ViewportNonInheritedData
  {
    computed::Zoom Zoom {InitialZoom()};

    KRYS_NODISCARD bool operator==(const ViewportNonInheritedData &) const noexcept = default;
  };
}
