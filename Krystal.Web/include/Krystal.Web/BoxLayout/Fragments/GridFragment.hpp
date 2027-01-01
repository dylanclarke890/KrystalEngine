#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief A grid container's tracks along one axis, implicit ones included.
  struct GridAxisFragment
  {
    List<LayoutUnit> TrackSizes;

    /// @brief How many of them come before the explicit grid.
    uint32 ExplicitStart {0};

    /// @brief How many its `repeat(auto-fill)` or `repeat(auto-fit)` made.
    uint32 AutoRepeatCount {0};

    bool IsSubgrid {false};
  };

  /// @brief A grid container's tracks as laid out, which `getComputedStyle` gives.
  /// @see https://drafts.csswg.org/css-grid-2/#resolved-track-list
  struct GridFragment : public RefCounted<GridFragment>
  {
    GridAxisFragment Columns;

    GridAxisFragment Rows;
  };
}
