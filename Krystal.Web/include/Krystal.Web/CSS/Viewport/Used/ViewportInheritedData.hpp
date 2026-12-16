#pragma once

#include "Krystal.Core/Attributes.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of CSS Viewport's properties that descendants take on.
  struct ViewportInheritedData
  {
    /// @brief The product of the `zoom` of the element and its ancestors.
    float Zoom {1.0f};

    KRYS_NODISCARD bool operator==(const ViewportInheritedData &) const noexcept = default;
  };
}
