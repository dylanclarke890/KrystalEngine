#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Editing/Selection/TextAffinity.hpp"

namespace krys::web
{
  class Position;
}

namespace krys::web::layout
{
  struct BoxFragment;
  struct SVGText;
}

namespace krys::web::painting
{
  class FragmentPlacement;
  struct PlacedFragment;

  /// @brief Where a caret is: in the space of the fragment of what it's in or beside.
  struct PlacedCaret
  {
    const PlacedFragment *Placed {nullptr};
    RectF Rect;

    /// @brief The fragment whose content it's painted with, and where it is from that's border box's top
    /// left.
    const layout::BoxFragment *Container {nullptr};
    RectF RectInContainer;

    /// @brief The SVG text it's painted with instead, in whose user space @p Rect is, if it's in that.
    const layout::SVGText *SVGText {nullptr};
  };

  /// @brief Where the caret for @p position is, which @p affinity puts at the end of one line or the start
  /// of the next where it's both. It's null if nothing's rendered there.
  KRYS_NODISCARD Maybe<PlacedCaret> CaretAt(const FragmentPlacement &placement, const Position &position,
                                            Affinity affinity) noexcept;

  /// @brief Whether @p caret stays where it is as the page scrolls.
  KRYS_NODISCARD bool IsCaretFixed(const PlacedCaret &caret) noexcept;
}
