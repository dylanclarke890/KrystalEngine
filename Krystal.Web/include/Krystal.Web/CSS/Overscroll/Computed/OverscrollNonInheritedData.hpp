#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Overscroll/Computed/OverscrollBehavior.hpp"

namespace krys::web::css::computed
{
  struct OverscrollNonInheritedData
  {
    OverscrollBehavior OverscrollBehaviorX {InitialOverscrollBehaviorX()};
    OverscrollBehavior OverscrollBehaviorY {InitialOverscrollBehaviorY()};

    KRYS_NODISCARD bool operator==(const OverscrollNonInheritedData &) const noexcept = default;
  };
}
