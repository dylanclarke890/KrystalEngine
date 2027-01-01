#include "Krystal.Web/Painting/FragmentPainter.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/CSS/HighlightApi/HighlightRegistry.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/DisplayLists/DisplayList.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/Painting/Boxes/BackgroundPainting.hpp"
#include "Krystal.Web/Painting/Boxes/BoxDecorations.hpp"
#include "Krystal.Web/Painting/Boxes/FragmentBounds.hpp"
#include "Krystal.Web/Painting/FragmentPaintScope.hpp"
#include "Krystal.Web/Painting/FragmentQueries.hpp"
#include "Krystal.Web/Painting/Layers/FragmentPieces.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    /// @brief What's in the `<foreignObject>` @p fragment, with its sticky boxes where scrolling has moved
    /// them to, or null if it has none.
    KRYS_NODISCARD Maybe<layout::BoxFragment> WithStuckFragments(const layout::SVGFragment &fragment,
                                                                 const FragmentPaintScope &scope) noexcept
    {
      auto viewport = scope.Viewport;
      viewport.MoveBy(-LayoutPoint(fragment.Viewport.Location()));
      return WithStuckFragments(*scope.Tree, *fragment.ForeignContent, *scope.ScrollStates, viewport);
    }

    /// @brief The fragment in the tree under @p copy that's where @p fragment is in the one under @p root, of
    /// which it's a copy, or null if it isn't in that.
    KRYS_NODISCARD const layout::BoxFragment *SameFragmentIn(const layout::BoxFragment &copy,
                                                             const layout::BoxFragment &root,
                                                             const layout::BoxFragment &fragment) noexcept
    {
      if (&root == &fragment)
      {
        return &copy;
      }
      for (size_t index = 0; index < root.Children.size(); ++index)
      {
        if (const auto *same = SameFragmentIn(copy.Children[index], root.Children[index], fragment))
        {
          return same;
        }
      }
      return nullptr;
    }

    /// @brief The box of the `<foreignObject>` @p fragment, in whose content's initial containing block's
    /// fragment @p root it is, where it's painted: in the `<foreignObject>`'s user space.
    KRYS_NODISCARD PositionedFragment ForeignObjectBox(const layout::SVGFragment &fragment,
                                                       const layout::BoxFragment &root) noexcept
    {
      const auto &box = root.Children.front();
      auto borderBox = box.BorderBoxRect;
      borderBox.MoveBy(LayoutPoint(fragment.Viewport.Location()));
      return {.Fragment = &box, .BorderBox = borderBox};
    }
  }

  void PaintForeignContent(GraphicsContext &context, const layout::SVGFragment &fragment,
                           const FragmentPaintScope &outerScope, float deviceScaleFactor) noexcept
  {
    auto scope = outerScope;
    scope.OuterClips = nullptr;
    // As in the render tree, there are none in SVG content.
    scope.BackdropRoot = nullptr;
    scope.Pieces = nullptr;
    auto wholePart = PaintedPart {};
    if (scope.Part && scope.Part->Within && scope.PaintsText(*fragment.GeneratingBox))
    {
      // The boxes in it are in a tree of their own.
      wholePart = *scope.Part;
      wholePart.Within = nullptr;
      scope.Part = &wholePart;
    }
    auto stuck = WithStuckFragments(fragment, scope);
    const auto &root = stuck ? *stuck : *fragment.ForeignContent;
    Maybe<FragmentSelectionStates> selectionStates;
    if (scope.SelectionStates)
    {
      selectionStates = *scope.SelectionStates;
      CollectFragmentSelectionGeometry(*selectionStates, root, {});
      scope.SelectionStates = &*selectionStates;
    }
    HashSet<const layout::Box *> isolatedBoxes;
    FindIsolatedBoxes(root, isolatedBoxes);
    scope.IsolatedBoxes = &isolatedBoxes;
    scope.KnownContexts = nullptr;
    HashMap<const layout::BoxFragment *, MotionPathData> motionPaths;
    FragmentAncestors ancestors;
    ancestors.push_back({&root, {}});
    CollectMotionPaths(ancestors, motionPaths, deviceScaleFactor);
    scope.MotionPaths = &motionPaths;
    auto positioned = ForeignObjectBox(fragment, root);
    const auto &box = *positioned.Fragment;
    const auto &borderBox = positioned.BorderBox;
    // Its effects and transform are its SVG fragment's.
    auto isolates = IsolatesBlending(*box.GeneratingBox, scope);
    if (isolates)
    {
      context.BeginTransparencyLayer(1);
    }
    PaintBoxDecorations(context, box, borderBox, scope, deviceScaleFactor);
    PaintStackingContext(context, box, borderBox.Location(), scope, deviceScaleFactor);
    if (isolates)
    {
      context.EndTransparencyLayer();
    }
    if (ScrollbarTheme::Theme().UsesOverlayScrollbars())
    {
      PaintOverlayScrollbars(context, root, LayoutPoint(fragment.Viewport.Location()), scope, {},
                             deviceScaleFactor);
    }
  }

  RectF ForeignContentInkBounds(const layout::SVGFragment &fragment, const FragmentPaintScope &outerScope,
                                float deviceScaleFactor) noexcept
  {
    auto scope = outerScope;
    scope.KnownContexts = nullptr;
    auto stuck = WithStuckFragments(fragment, scope);
    auto positioned = ForeignObjectBox(fragment, stuck ? *stuck : *fragment.ForeignContent);
    return RectF(FragmentLayerBounds(positioned, positioned.BorderBox, scope, deviceScaleFactor));
  }

  void PaintFragmentTree(const layout::BoxTree &tree, const layout::BoxFragment &laidOut,
                         GraphicsContext &context, const FragmentScrollStates &scrollStates,
                         float deviceScaleFactor, const AffineTransform &toView, const Colour &base,
                         FragmentCarets carets, FragmentPieceRecorder *pieces,
                         const LayeredScrollers *scrollers, KnownStackingContexts *known,
                         const Maybe<layout::StickyOffsets> *knownSticky, const PaintedPart *part) noexcept
  {
    // Layers move the sticky boxes, unless what's worked out from where they are is painted too.
    const auto isMovedByLayers = pieces && !tree.GetDocument().Selection().PaintedRange();
    const auto found = isMovedByLayers && !knownSticky ? StickyOffsetsIn(tree, laidOut, scrollStates)
                                                       : Maybe<layout::StickyOffsets> {};
    const auto &stickyOffsets = isMovedByLayers && knownSticky ? *knownSticky : found;
    auto stuck =
      stickyOffsets ? Maybe<layout::BoxFragment> {} : WithStuckFragments(tree, laidOut, scrollStates);
    const auto &root = stuck ? *stuck : laidOut;
    if (carets.Root && carets.Root != &root)
    {
      // They're in another copy than this one's, if sticky boxes have been moved in either.
      // FIXME: Carets in a `<foreignObject>` with sticky boxes in it.
      for (auto &caret : carets.Carets)
      {
        if (const auto *container =
              caret.Container ? SameFragmentIn(root, *carets.Root, *caret.Container) : nullptr)
        {
          caret.Container = container;
        }
      }
    }
    Maybe<Pair<dom::BoundaryPoint, dom::BoundaryPoint>> selection;
    Maybe<FragmentSelectionStates> selectionStates;
    const auto showsSelection = !part || !part->IsWithoutSelection;
    if (auto range = showsSelection ? tree.GetDocument().Selection().PaintedRange() : null)
    {
      selection.emplace(FragmentBoundaryPoint(range->first), FragmentBoundaryPoint(range->second));
      selectionStates = CollectFragmentSelectionStates(tree, range->first, range->second);
      CollectFragmentSelectionGeometry(*selectionStates, root, {});
    }
    // Fragments that have stuck are copies.
    auto ofCopies = KnownStackingContexts {};
    const auto &effects = (known && !stuck ? *known : ofCopies).EffectsIn(root, deviceScaleFactor);
    auto scope = FragmentPaintScope {.CanvasBackgroundBox = CanvasBackgroundBox(root),
                                     .Viewport = root.BorderBoxRect,
                                     .Tree = &tree,
                                     .ScrollStates = &scrollStates,
                                     .Selection = &selection,
                                     .SelectionStates = selectionStates ? &*selectionStates : nullptr,
                                     .Effects = root.RareData().BoxEffects.get(),
                                     .View = ViewRect(root),
                                     .IsolatedBoxes = &effects.IsolatedBoxes,
                                     .MotionPaths = &effects.MotionPaths,
                                     .Carets = &carets.Carets,
                                     .Part = part};
    auto isUsed = [](const HighlightRegistry *registry)
    {
      return registry && !registry->IsEmpty();
    };
    if (selection || isUsed(tree.GetDocument().HighlightRegistryIfExists())
        || isUsed(tree.GetDocument().FragmentHighlightRegistryIfExists()))
    {
      constexpr auto HighlightReach = 64_lu;
      scope.HighlightReach = HighlightReach;
    }
    {
      GraphicsContextStateSaver stateSaver(context, !toView.IsIdentity());
      if (!toView.IsIdentity())
      {
        if (!part)
        {
          context.Clip(RectF(root.BorderBoxRect));
        }
        context.ConcatTransform(toView);
      }
      auto backdropRoot = FragmentBackdropRoot {
        .Paint = [&](GraphicsContext &backdropContext, FragmentBackdropStop &stop)
        {
          auto backdropScope = scope;
          backdropScope.BackdropStop = &stop;
          if (auto fromView = toView.Inverse(); fromView && base.IsVisible())
          {
            backdropContext.FillRect(fromView->MapRect(RectF(scope.View)), base);
          }
          PaintStackingContext(backdropContext, root, {}, backdropScope, deviceScaleFactor);
        }};
      auto pageScope = scope;
      pageScope.BackdropRoot = &backdropRoot;
      pageScope.Pieces = pieces;
      pageScope.Scrollers = scrollers;
      pageScope.KnownContexts = stuck ? nullptr : known;
      pageScope.StickyOffsets = stickyOffsets ? &*stickyOffsets : nullptr;
      if (pieces && stuck)
      {
        pieces->AddStaying(nullptr, null);
      }
      auto page = root.ScrollableOverflow;
      page.Unite(LayoutRect(LayoutPoint {}, root.BorderBoxRect.Size()));
      const auto scrolls = page.Size() != root.BorderBoxRect.Size();
      // In steps, so that its layer isn't resized each time that it grows or shrinks.
      constexpr auto Step = 2'048;
      page.SetHeight(LayoutUnit((page.Height().Ceil() + Step - 1) / Step * Step));
      if (pieces && scrolls && toView.IsIdentity())
      {
        pageScope.Page = &page;
      }
      pageScope.PiecesAround = pieces;
      pageScope.BlendsAcross = pieces ? &pieces->BlendsAcross() : nullptr;
      pageScope.KeepsBlendedWhole = pieces && pieces->KeepsBlendedWhole();
      PaintStackingContext(context, root, {}, pageScope, deviceScaleFactor);
      if (pieces && pieces->HasOwn()
          && (root.HasVerticalScrollbar || root.HasHorizontalScrollbar
              || ScrollbarTheme::Theme().UsesOverlayScrollbars()))
      {
        // The scrollbars are over all of it.
        pieces->EnterShared();
      }
      if (part)
      {
        return;
      }
      auto viewportScroll = FragmentScrollOffset(*root.GeneratingBox, scope);
      if (ScrollbarTheme::Theme().UsesOverlayScrollbars())
      {
        PaintOverlayScrollbars(context, root, root.BorderBoxRect.Location() - viewportScroll, scope,
                               {FragmentOverflowClipOf(root, root.BorderBoxRect.Location(), viewportScroll)},
                               deviceScaleFactor);
      }
    }
    PaintViewportScrollbars(context, root, scope, toView);
  }
}
