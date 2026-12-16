#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarColor.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Scrollbars Styling's inherited properties.
  struct ScrollbarsInheritedData
  {
    computed::ScrollbarColor ScrollbarColor {InitialScrollbarColor()};

    KRYS_NODISCARD bool operator==(const ScrollbarsInheritedData &) const noexcept = default;
  };
}
