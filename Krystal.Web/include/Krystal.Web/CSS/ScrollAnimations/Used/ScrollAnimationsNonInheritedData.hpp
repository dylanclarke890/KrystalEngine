#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollTimelines.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelines.hpp"

namespace krys::web::css::used
{
  struct ScrollAnimationsNonInheritedData
  {
    computed::ScrollTimelines ScrollTimelines;
    computed::ViewTimelines ViewTimelines;

    KRYS_NODISCARD bool operator==(const ScrollAnimationsNonInheritedData &) const noexcept = default;
  };
}
