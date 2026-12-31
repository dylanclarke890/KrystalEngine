#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief The heights that something other than its style says a box has while its widths are measured.
  struct KnownHeights
  {
    /// @brief Its containing block's, if that's not the last one it was laid out with: a grid item's is its
    /// grid area.
    Maybe<LayoutUnit> ContainingBlock {};

    /// @brief Its content's, which it may be stretched to.
    Maybe<LayoutUnit> Content {};

    /// @brief Whether its minimum and maximum heights don't limit it.
    bool IgnoresLimits {false};

    /// @brief These are as in LayoutConstraints.
    bool MeasuresContentHeight {false};
    bool HasIndefiniteHeight {false};
  };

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

    /// @brief How far down `align-content` has its content, once that's known, if it's laid out again in
    /// columns for that.
    Maybe<LayoutUnit> AlignedContentOffset {};

    /// @brief Whether its container's `margin-trim` trims its top margin, and whether it trims any of its
    /// margins that its grid has taken into account.
    bool TrimsTopMargin {false};
    bool HasMarginsTrimmedByGrid {false};

    /// @brief Whether it's laid out for its content's height, as if its height were auto and nothing limited
    /// it.
    bool MeasuresContentHeight {false};

    /// @brief Whether percentages of the height it's given don't resolve: it was flexed to that from an
    /// indefinite basis, in a column with no definite height.
    bool HasIndefiniteHeight {false};

    /// @brief Whether only its sizes and baselines are asked for: its fragment may have nothing in it.
    bool OnlyMeasures {false};

    KRYS_NODISCARD bool operator==(const LayoutConstraints &) const noexcept = default;
  };
}
