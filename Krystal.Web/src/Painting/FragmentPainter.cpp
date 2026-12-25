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
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Ranges/BoundaryPoint.hpp"
#include "Krystal.Web/Editing/Position.hpp"
#include "Krystal.Web/Editing/Selection/FrameSelection.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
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
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Layers/PositionedFragments.hpp"
#include "Krystal.Web/Painting/Layers/ScrollbarPainting.hpp"
#include "Krystal.Web/Painting/Layers/StackingContexts.hpp"
#include "Krystal.Web/Painting/SVG/SVGPainter.hpp"
#include "Krystal.Web/Painting/Text/FragmentHighlights.hpp"
#include "Krystal.Web/Painting/Text/SelectionPainting.hpp"
#include "Krystal.Web/Platform/Scrolling/ScrollbarTheme.hpp"
#include "Krystal.Web/Rendering/Painting/BackgroundPainter.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::painting
{
  namespace
  {
    /// @brief Whether there's a sticky box under @p fragment, or on its lines.
    KRYS_NODISCARD bool HasStickyFragments(const layout::BoxFragment &fragment) noexcept
    {
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox->IsStickyPositioned())
          {
            return true;
          }
        }
      }
      return std::ranges::any_of(
        fragment.Children, [](const layout::BoxFragment &child)
        { return child.GeneratingBox->IsStickyPositioned() || HasStickyFragments(child); });
    }

    /// @brief @p root, an initial containing block's fragment, with its sticky boxes where scrolling has
    /// moved them to, or null if it has none. @p viewport is where the viewport is, if not where it is.
    KRYS_NODISCARD Maybe<layout::BoxFragment>
      WithStuckFragments(const layout::BoxFragment &root, const FragmentScrollStates &scrollStates,
                         const Maybe<LayoutRect> &viewport = null) noexcept
    {
      if (!HasStickyFragments(root))
      {
        return null;
      }
      auto stuck = root;
      layout::ApplyStickyPositions(
        stuck,
        [&](const layout::Box &box)
        {
          auto it = scrollStates.find(&box);
          return it == scrollStates.end()
                   ? LayoutSize {}
                   : LayoutSize(LayoutUnit(it->second.Position.X()), LayoutUnit(it->second.Position.Y()));
        },
        viewport);
      return stuck;
    }

    /// @brief The same for what's in the `<foreignObject>` @p fragment.
    KRYS_NODISCARD Maybe<layout::BoxFragment> WithStuckFragments(const layout::SVGFragment &fragment,
                                                                 const FragmentPaintScope &scope) noexcept
    {
      auto viewport = scope.Viewport;
      viewport.MoveBy(-LayoutPoint(fragment.Viewport.Location()));
      return WithStuckFragments(*fragment.ForeignContent, *scope.ScrollStates, viewport);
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
    HashMap<const layout::BoxFragment *, MotionPathData> motionPaths;
    auto ancestors = List<FragmentAncestor> {{&root, {}}};
    CollectMotionPaths(ancestors, motionPaths, deviceScaleFactor);
    scope.MotionPaths = &motionPaths;
    auto positioned = ForeignObjectBox(fragment, root);
    const auto &[box, borderBox, inlineBox, zIndex, clips] = positioned;
    // Its effects and transform are its SVG fragment's.
    auto isolates = IsolatesBlending(*box->GeneratingBox, scope);
    if (isolates)
    {
      context.BeginTransparencyLayer(1);
    }
    PaintBoxDecorations(context, *box, borderBox, scope, deviceScaleFactor);
    PaintStackingContext(context, *box, borderBox.Location(), scope, deviceScaleFactor);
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

  RectF ForeignContentInkBounds(const layout::SVGFragment &fragment, const FragmentPaintScope &scope,
                                float deviceScaleFactor) noexcept
  {
    auto stuck = WithStuckFragments(fragment, scope);
    auto positioned = ForeignObjectBox(fragment, stuck ? *stuck : *fragment.ForeignContent);
    return RectF(FragmentLayerBounds(positioned, positioned.BorderBox, scope, deviceScaleFactor));
  }

  void PaintFragmentTree(const layout::BoxTree &tree, const layout::BoxFragment &laidOut,
                         GraphicsContext &context, const FragmentScrollStates &scrollStates,
                         float deviceScaleFactor) noexcept
  {
    auto stuck = WithStuckFragments(laidOut, scrollStates);
    const auto &root = stuck ? *stuck : laidOut;
    Maybe<Pair<dom::BoundaryPoint, dom::BoundaryPoint>> selection;
    Maybe<FragmentSelectionStates> selectionStates;
    if (auto range = tree.GetDocument().Selection().PaintedRange())
    {
      selection.emplace(FragmentBoundaryPoint(range->first), FragmentBoundaryPoint(range->second));
      selectionStates = CollectFragmentSelectionStates(tree, range->first, range->second);
      CollectFragmentSelectionGeometry(*selectionStates, root, {});
    }
    HashSet<const layout::Box *> isolatedBoxes;
    FindIsolatedBoxes(root, isolatedBoxes);
    HashMap<const layout::BoxFragment *, MotionPathData> motionPaths;
    auto ancestors = List<FragmentAncestor> {{&root, {}}};
    CollectMotionPaths(ancestors, motionPaths, deviceScaleFactor);
    auto scope = FragmentPaintScope {.CanvasBackgroundBox = CanvasBackgroundBox(root),
                                     .Viewport = root.BorderBoxRect,
                                     .Tree = &tree,
                                     .ScrollStates = &scrollStates,
                                     .Selection = &selection,
                                     .SelectionStates = selectionStates ? &*selectionStates : nullptr,
                                     .Effects = root.BoxEffects.get(),
                                     .View = ViewRect(root),
                                     .IsolatedBoxes = &isolatedBoxes,
                                     .MotionPaths = &motionPaths};
    PaintStackingContext(context, root, {}, scope, deviceScaleFactor);
    auto viewportScroll = FragmentScrollOffset(*root.GeneratingBox, scope);
    if (ScrollbarTheme::Theme().UsesOverlayScrollbars())
    {
      PaintOverlayScrollbars(context, root, root.BorderBoxRect.Location() - viewportScroll, scope,
                             {FragmentOverflowClipOf(root, root.BorderBoxRect.Location(), viewportScroll)},
                             deviceScaleFactor);
    }
    PaintViewportScrollbars(context, root, scope);
  }
}
