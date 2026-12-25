#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/Effects/MotionPath.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"

namespace krys::web::dom
{
  struct BoundaryPoint;
}

namespace krys::web::layout
{
  class SVGBoxEffects;
  struct SVGFragment;
}

namespace krys::web::painting
{
  struct FragmentSelectionStates;

  /// @brief The element whose paint `context-fill` and `context-stroke` are, in what's drawn for it.
  /// @see https://svgwg.org/svg2-draft/painting.html#TermContextElement
  struct SVGPaintContext
  {
    /// @brief The `<use>`, or the shape that has the marker.
    const layout::SVGFragment *Element {nullptr};

    /// @brief What takes its user space to the one that's painted in.
    AffineTransform Space;

    /// @brief The context that the element itself is in, in its user space, or null if it's in none.
    const SVGPaintContext *Outer {nullptr};
  };

  struct FragmentOverflowClip;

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

    /// @brief Where the boxes that move along a path are in their containing blocks, if it depends on that.
    const HashMap<const layout::BoxFragment *, MotionPathData> *MotionPaths {nullptr};

    /// @brief The overflow clips around the stacking context that's painted, if there are layers in it that
    /// not all of them clip: then what's in it is clipped to them, and not all of it at once.
    const List<FragmentOverflowClip> *OuterClips {nullptr};

    /// @brief The context element of the SVG content that's painted, if it has one.
    Maybe<SVGPaintContext> PaintContext;

    /// @brief This for something else that what's painted refers to, which isn't in its context.
    KRYS_NODISCARD FragmentPaintScope WithoutPaintContext() const noexcept
    {
      auto scope = *this;
      scope.PaintContext = null;
      return scope;
    }
  };
}
