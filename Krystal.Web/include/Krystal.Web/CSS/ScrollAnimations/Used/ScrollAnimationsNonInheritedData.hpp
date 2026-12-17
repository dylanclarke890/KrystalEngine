#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollTimelines.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelines.hpp"

namespace krys::web::css::used
{
  /// @brief The used values of Scroll-driven Animations' properties.
  struct ScrollAnimationsNonInheritedData
  {
    /// @brief The timelines `scroll-timeline-*` and `view-timeline-*` create.
    computed::ScrollTimelines ScrollTimelines;
    computed::ViewTimelines ViewTimelines;

    KRYS_NODISCARD bool operator==(const ScrollAnimationsNonInheritedData &) const noexcept = default;
  };
}
