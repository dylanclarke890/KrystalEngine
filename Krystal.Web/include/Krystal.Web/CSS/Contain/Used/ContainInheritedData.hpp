#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Contain/Computed/ContentVisibility.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of CSS Containment's properties that descendants take on.
  struct ContainInheritedData
  {
    /// @brief The `content-visibility` whose skipped contents the element is in, or its own.
    computed::ContentVisibility ContentVisibility {computed::ContentVisibility::Visible};

    KRYS_NODISCARD bool operator==(const ContainInheritedData &) const noexcept = default;
  };
}
