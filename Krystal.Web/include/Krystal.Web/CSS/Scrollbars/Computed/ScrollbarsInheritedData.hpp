#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarColor.hpp"

namespace krys::web::css::computed
{
  struct ScrollbarsInheritedData
  {
    computed::ScrollbarColor ScrollbarColor {InitialScrollbarColor()};

    KRYS_NODISCARD bool operator==(const ScrollbarsInheritedData &) const noexcept = default;
  };
}
