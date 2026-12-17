#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"

namespace krys::web::css::used
{
  struct PointerEventsInheritedData
  {
    computed::TouchAction TouchAction {computed::InitialTouchAction()};

    KRYS_NODISCARD bool operator==(const PointerEventsInheritedData &) const noexcept = default;
  };
}
