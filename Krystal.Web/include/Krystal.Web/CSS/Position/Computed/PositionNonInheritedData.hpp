#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"
#include "Krystal.Web/CSS/Position/Computed/Overlay.hpp"
#include "Krystal.Web/CSS/Position/Computed/PositionType.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Positioned Layout's properties, none of which are inherited.
  struct PositionNonInheritedData
  {
    PositionType Position {InitialPosition()};
    InsetBox Inset {InitialTop()};
    computed::Overlay Overlay {InitialOverlay()};

    KRYS_NODISCARD bool operator==(const PositionNonInheritedData &) const noexcept = default;
  };
}
