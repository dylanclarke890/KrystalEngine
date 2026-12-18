#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/ScrollAnchoring/Computed/OverflowAnchor.hpp"

namespace krys::web::css::computed
{
  struct ScrollAnchoringNonInheritedData
  {
    computed::OverflowAnchor OverflowAnchor {InitialOverflowAnchor()};

    KRYS_NODISCARD bool operator==(const ScrollAnchoringNonInheritedData &) const noexcept = default;
  };
}
