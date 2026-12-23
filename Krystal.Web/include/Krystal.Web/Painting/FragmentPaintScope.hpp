#pragma once

#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"

namespace krys::web::dom
{
  struct BoundaryPoint;
}

namespace krys::web::layout
{
  class SVGBoxEffects;
}

namespace krys::web::painting
{
  struct FragmentSelectionStates;

  /// @brief What painting a fragment tree needs throughout.
  struct FragmentPaintScope
  {
    /// @brief The box whose background the canvas paints, which doesn't paint it itself.
    const layout::Box *CanvasBackgroundBox {nullptr};

    /// @brief The viewport, which fixed backgrounds are attached to.
    LayoutRect Viewport;

    /// @brief The box tree laid out, which knows the boxes' elements.
    const layout::BoxTree *Tree {nullptr};

    /// @brief How far the scroll containers that have moved are scrolled.
    const FragmentScrollStates *ScrollStates {nullptr};

    /// @brief Where the selection's painted highlight starts and ends, if it's a range.
    const Maybe<Pair<dom::BoundaryPoint, dom::BoundaryPoint>> *Selection {nullptr};

    /// @brief The boxes the selection covers, if it's a range.
    const FragmentSelectionStates *SelectionStates {nullptr};

    /// @brief Whether text and its decorations are painted black, without shadows, as a mask for a
    /// background clipped to text.
    bool ForceBlackText {false};

    /// @brief What the boxes' effects refer to in SVG, if anything.
    const layout::SVGBoxEffects *Effects {nullptr};

    /// @brief The view, which the canvas covers: the viewport and the scrollbars beside it.
    LayoutRect View;

    /// @brief Whether what's painted is in a transformed box, where fixed backgrounds scroll.
    bool IsTransformed {false};

    /// @brief The boxes painted as groups to keep what blends in them from what's under them.
    const HashSet<const layout::Box *> *IsolatedBoxes {nullptr};
  };
}
