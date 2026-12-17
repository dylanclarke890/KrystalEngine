#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderCollapse.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderSpacing.hpp"
#include "Krystal.Web/CSS/Tables/Computed/CaptionSide.hpp"
#include "Krystal.Web/CSS/Tables/Computed/EmptyCells.hpp"

namespace krys::web::css::computed
{
  struct TablesInheritedData
  {
    computed::BorderCollapse BorderCollapse {InitialBorderCollapse()};
    computed::CaptionSide CaptionSide {InitialCaptionSide()};
    computed::EmptyCells EmptyCells {InitialEmptyCells()};
    computed::BorderSpacing BorderSpacing {InitialBorderSpacing()};

    KRYS_NODISCARD bool operator==(const TablesInheritedData &) const noexcept = default;
  };
}
