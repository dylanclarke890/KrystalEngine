#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css::used
{
  struct ViewportInheritedData
  {
    float Zoom {1.0f};

    KRYS_NODISCARD bool operator==(const ViewportInheritedData &) const noexcept = default;
  };
}
