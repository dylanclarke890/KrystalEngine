#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Clear.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/Float.hpp"
#include "Krystal.Web/CSS/CSS2/Computed/ZIndex.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS 2's properties that no module defines, none of which are inherited.
  struct CSS2NonInheritedData
  {
    computed::Clear Clear {InitialClear()};
    Float Floating {InitialFloating()};
    ZIndex SpecifiedZIndex {InitialSpecifiedZIndex()};

    KRYS_NODISCARD bool operator==(const CSS2NonInheritedData &) const noexcept = default;
  };
}
