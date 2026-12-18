#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of CSS 2's properties that no module defines.
  struct CSS2NonInheritedData
  {
    computed::ZIndex ZIndex {InitialZIndex()};
    bool IgnoresFloat {false};

    KRYS_NODISCARD bool operator==(const CSS2NonInheritedData &) const noexcept = default;
  };
}
