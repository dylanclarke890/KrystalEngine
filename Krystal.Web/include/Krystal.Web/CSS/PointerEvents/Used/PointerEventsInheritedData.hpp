#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of Pointer Events' properties that are passed on to descendants.
  struct PointerEventsInheritedData
  {
    /// @brief `touch-action`, intersected with the ancestors'.
    computed::TouchAction TouchAction {computed::InitialTouchAction()};

    KRYS_NODISCARD bool operator==(const PointerEventsInheritedData &) const noexcept = default;
  };
}
