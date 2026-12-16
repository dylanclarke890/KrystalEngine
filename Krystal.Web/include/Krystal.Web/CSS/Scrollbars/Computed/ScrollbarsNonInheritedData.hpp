#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Scrollbars Styling's properties that aren't inherited.
  struct ScrollbarsNonInheritedData
  {
    computed::ScrollbarWidth ScrollbarWidth {InitialScrollbarWidth()};

    KRYS_NODISCARD bool operator==(const ScrollbarsNonInheritedData &) const noexcept = default;
  };
}
