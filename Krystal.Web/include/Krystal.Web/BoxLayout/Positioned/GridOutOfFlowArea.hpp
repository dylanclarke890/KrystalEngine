#pragma once

#include "Krystal.Web/BoxLayout/Grid/GridTrackSizer.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief Where a grid container's content box is, from its border box's top left, which way its columns
  /// run, and an absolutely positioned child's grid area in it.
  struct GridOutOfFlowArea
  {
    LayoutPoint ContentOrigin;
    LayoutUnit ContentWidth;
    bool LeftToRight {true};
    GridOutOfFlowItem Item;
  };
}
