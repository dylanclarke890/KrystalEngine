#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Painting/Effects/MotionPath.hpp"
#include "Krystal.Web/Painting/FragmentPainter.hpp"

namespace krys::web
{
  class GraphicsContext;
}

namespace krys::web::dom
{
  struct BoundaryPoint;
}

namespace krys::web::layout
{
  class SVGBoxEffects;
  struct BoxFragment;
  struct SVGFragment;
}

namespace krys::web::painting
{
  struct LayeredScrollers;
  class FragmentPieceRecorder;
  class KnownStackingContexts;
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

  /// @brief A box whose backdrop is being painted, which that stops at: what's painted after it is over it.
  struct FragmentBackdropStop
  {
    const layout::BoxFragment *Fragment {nullptr};
    bool IsReached {false};
  };

  /// @brief What the backdrops of the boxes in it are made of: an element painted as a group, or the page.
  /// @see https://drafts.csswg.org/filter-effects-2/#BackdropRoot
  struct FragmentBackdropRoot
  {
    /// @brief Paints it, as far as what it's given says, in the space it's in.
    Func<void(GraphicsContext &, FragmentBackdropStop &)> Paint;
  };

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

    /// @brief What the backdrops of what's painted are made of, or null if they aren't painted.
    const FragmentBackdropRoot *BackdropRoot {nullptr};

    /// @brief What takes the space that's painted in to the backdrop root's.
    AffineTransform ToBackdropRoot;

    /// @brief The box whose backdrop is being painted, if one's is.
    FragmentBackdropStop *BackdropStop {nullptr};

    /// @brief The carets to paint, if there are any.
    const List<FragmentCaret> *Carets {nullptr};

    /// @brief What cuts it into pieces, unless it's in something drawn as a whole.
    FragmentPieceRecorder *Pieces {nullptr};

    /// @brief Where the page is, from its top left, if all of it scrolls together, so that a layer can.
    const LayoutRect *Page {nullptr};

    /// @brief How far that layer scrolls it, in it.
    Maybe<LayoutSize> PageScroll;

    /// @brief Set if something is blended that pieces can't, and whether what isolates blending is painted
    /// whole for that.
    bool *BlendsAcross {nullptr};
    bool KeepsBlendedWhole {false};

    /// @brief The layers that are known from when what's laid out was last painted, if it's that and not
    /// anything in it with a tree of its own.
    KnownStackingContexts *KnownContexts {nullptr};

    /// @brief How far the innermost layer around it that scrolls does, if there's one.
    Maybe<LayoutSize> LayerScroll;

    /// @brief How far the sticky boxes are moved, if their fragments haven't been.
    const layout::StickyOffsets *StickyOffsets {nullptr};

    /// @brief The scroll containers whose content layers scroll, if any do, and the one that's painted for
    /// one.
    const LayeredScrollers *Scrollers {nullptr};
    const layout::BoxFragment *ScrolledByLayer {nullptr};

    /// @brief What cuts what that's in into pieces, or this if it's not in anything drawn as a whole: it's
    /// told of the backdrops that are painted, and of what stays where it is as that scrolls.
    FragmentPieceRecorder *PiecesAround {nullptr};

    /// @brief Whether a layer that it's in clips or transforms what's in it, which the pieces for boxes of
    /// their own then have to have in them, as it has no piece itself.
    bool IsClippedOrTransformed {false};

    /// @brief What clips the layers around it, if that's all that IsClippedOrTransformed is for.
    const List<FragmentOverflowClip> *LayerClips {nullptr};

    /// @brief The context element of the SVG content that's painted, if it has one.
    Maybe<SVGPaintContext> PaintContext;

    /// @brief How far outside what shows something still has to be to be left out, for what the selection's
    /// and highlights' styles have it draw past its own bounds, such as shadows.
    LayoutUnit HighlightReach;

    /// @brief The part that's painted, if it isn't all of it.
    const PaintedPart *Part {nullptr};

    /// @brief Whether what @p box paints itself is painted: its decorations, lines and replaced content.
    KRYS_NODISCARD bool Paints(const layout::Box &box) const noexcept;

    /// @brief Whether the text in @p box is painted, or what of it is selected.
    KRYS_NODISCARD bool PaintsText(const layout::Box &box) const noexcept;

    KRYS_NODISCARD bool PaintsSelectionOnly() const noexcept
    {
      return Part && Part->IsSelectionOnly;
    }

    /// @brief This for something else that what's painted refers to, which isn't in its context.
    KRYS_NODISCARD FragmentPaintScope WithoutPaintContext() const noexcept
    {
      auto scope = *this;
      scope.PaintContext = null;
      return scope;
    }
  };
}
