#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/AnchorName.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryFallbacks.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionTryOrder.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionVisibility.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Anchor Positioning's properties, none of which are inherited.
  struct AnchorPositionNonInheritedData
  {
    AnchorName AnchorNames {InitialAnchorNames()};
    NameScope AnchorScope {InitialAnchorScope()};
    computed::PositionAnchor PositionAnchor {InitialPositionAnchor()};
    computed::PositionArea PositionArea {InitialPositionArea()};
    computed::PositionTryFallbacks PositionTryFallbacks {InitialPositionTryFallbacks()};
    computed::PositionTryOrder PositionTryOrder {InitialPositionTryOrder()};
    computed::PositionVisibility PositionVisibility {InitialPositionVisibility()};

    KRYS_NODISCARD bool operator==(const AnchorPositionNonInheritedData &) const noexcept = default;
  };
}
