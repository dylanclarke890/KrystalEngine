#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Overflow/Computed/BlockEllipsis.hpp"

namespace krys::web::css::computed
{
  struct OverflowInheritedData
  {
    computed::BlockEllipsis BlockEllipsis {InitialBlockEllipsis()};

    KRYS_NODISCARD bool operator==(const OverflowInheritedData &) const noexcept = default;
  };
}
