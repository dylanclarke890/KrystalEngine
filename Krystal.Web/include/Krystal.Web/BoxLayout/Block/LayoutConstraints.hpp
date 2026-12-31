#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief What a box is given to be laid out in: its style and what's in it decide the rest.
  struct LayoutConstraints
  {
    LayoutUnit ContainingBlockWidth;

    /// @brief How high its containing block is, if that's definite.
    Maybe<LayoutUnit> ContainingBlockHeight {};

    /// @brief Where its parent's content box starts, and where it's expected in its parent, both from that
    /// one's border box.
    LayoutUnit Left {};
    LayoutUnit Top {};

    /// @brief How wide its border box is if it's to fit beside floats.
    Maybe<LayoutUnit> BorderBoxWidthBesideFloats {};

    /// @brief How large its content box and its scrollbars are, where something other than its style says
    /// so: its flex or grid container, its table or its insets.
    Maybe<LayoutUnit> ContentWidth {};
    Maybe<LayoutUnit> ContentHeight {};

    /// @brief The borders that its table gives it, if it's a cell.
    Maybe<BlockLayoutEdges> Borders {};

    /// @brief Whether only its sizes and baselines are asked for: its fragment may have nothing in it.
    bool OnlyMeasures {false};
  };
}
