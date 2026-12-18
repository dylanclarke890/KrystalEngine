#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarWidth.hpp"

namespace krys::web::css::computed
{
  struct ScrollbarsNonInheritedData
  {
    computed::ScrollbarWidth ScrollbarWidth {InitialScrollbarWidth()};

    KRYS_NODISCARD bool operator==(const ScrollbarsNonInheritedData &) const noexcept = default;
  };
}
