#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"

namespace krys::web::css::computed
{
  struct PointerEventsNonInheritedData
  {
    computed::TouchAction TouchAction {InitialTouchAction()};

    KRYS_NODISCARD bool operator==(const PointerEventsNonInheritedData &) const noexcept = default;
  };
}
