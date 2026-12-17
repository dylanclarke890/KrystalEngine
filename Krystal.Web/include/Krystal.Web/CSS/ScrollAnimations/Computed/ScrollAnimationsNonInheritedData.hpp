#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineAxes.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ProgressTimelineName.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Computed/ViewTimelineInset.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline NameScope InitialTimelineScope() noexcept
  {
    return keywords::None {};
  }

  /// @brief The computed values of Scroll-driven Animations' properties, none of which are inherited.
  struct ScrollAnimationsNonInheritedData
  {
    ProgressTimelineNames ScrollTimelineNames {InitialScrollTimelineNames()};
    ProgressTimelineAxes ScrollTimelineAxes {InitialScrollTimelineAxes()};
    NameScope TimelineScope {InitialTimelineScope()};
    ProgressTimelineNames ViewTimelineNames {InitialViewTimelineNames()};
    ProgressTimelineAxes ViewTimelineAxes {InitialViewTimelineAxes()};
    ViewTimelineInset ViewTimelineInsets {InitialViewTimelineInsets()};

    KRYS_NODISCARD bool operator==(const ScrollAnimationsNonInheritedData &) const noexcept = default;
  };
}
