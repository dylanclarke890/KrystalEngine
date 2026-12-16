#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Grid/Computed/FitTolerance.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridAutoFlow.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateAreas.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTemplateList.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTrackSizes.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Grid Layout's properties, none of which are inherited.
  struct GridNonInheritedData
  {
    computed::GridAutoFlow GridAutoFlow {InitialGridAutoFlow()};
    GridTrackSizes GridAutoColumns {InitialGridAutoColumns()};
    GridTrackSizes GridAutoRows {InitialGridAutoRows()};
    computed::GridTemplateAreas GridTemplateAreas {InitialGridTemplateAreas()};
    GridTemplateList GridTemplateColumns {InitialGridTemplateColumns()};
    GridTemplateList GridTemplateRows {InitialGridTemplateRows()};
    GridPosition GridItemColumnStart {InitialGridItemColumnStart()};
    GridPosition GridItemColumnEnd {InitialGridItemColumnEnd()};
    GridPosition GridItemRowStart {InitialGridItemRowStart()};
    GridPosition GridItemRowEnd {InitialGridItemRowEnd()};
    computed::FitTolerance FitTolerance {InitialFitTolerance()};

    KRYS_NODISCARD bool operator==(const GridNonInheritedData &) const noexcept = default;
  };
}
