#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetAnchor.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetDistance.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPosition.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetRotate.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of Motion Path's properties, none of which are inherited.
  struct MotionNonInheritedData
  {
    computed::OffsetAnchor OffsetAnchor {InitialOffsetAnchor()};
    computed::OffsetDistance OffsetDistance {InitialOffsetDistance()};
    computed::OffsetPath OffsetPath {InitialOffsetPath()};
    computed::OffsetPosition OffsetPosition {InitialOffsetPosition()};
    computed::OffsetRotate OffsetRotate {InitialOffsetRotate()};

    KRYS_NODISCARD bool operator==(const MotionNonInheritedData &) const noexcept = default;
  };
}
