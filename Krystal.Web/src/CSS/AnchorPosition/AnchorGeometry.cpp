#include "Krystal.Web/CSS/AnchorPosition/AnchorGeometry.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Positioned/AnchorScroll.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/AnchorPosition/DefaultAnchor.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Used/PositionArea.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/MulticolQueries.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Painting/Layers/LayerQueries.hpp"
#include "Krystal.Web/Painting/Layers/OverflowClips.hpp"
#include "Krystal.Web/Painting/Placement/ElementMetrics.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"

#include <algorithm>
#include <compare>

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD const painting::FragmentPlacement *PlacementFor(const Element &element) noexcept
    {
      auto *view = element.NodeDocument().View();
      return view ? view->LastPlacement() : nullptr;
    }

    KRYS_NODISCARD LayoutPoint LaidOutAt(const painting::PlacedFragment &placed) noexcept
    {
      return placed.LayoutLocation - placed.StickyOffset;
    }

    /// @brief The bounding rect of the border boxes of @p element where it's laid out, or null if it isn't.
    KRYS_NODISCARD Maybe<LayoutRect> LaidOutRectOf(const painting::FragmentPlacement &placement,
                                                   const Element &element) noexcept
    {
      Maybe<LayoutRect> bounds;
      for (const auto &placed : placement.FragmentsOf(element))
      {
        const auto rect = LayoutRect(LaidOutAt(placed), placed.IsBox() ? placed.Fragment->BorderBoxRect.Size()
                                                                       : LayoutSize(placed.Rect.Size()));
        if (bounds)
        {
          bounds->UniteEvenIfEmpty(rect);
        }
        else
        {
          bounds = rect;
        }
      }
      return bounds;
    }

    /// @brief Where the border box that @p placed is of would be if columns didn't break it.
    KRYS_NODISCARD LayoutPoint UnbrokenAt(const painting::PlacedFragment &placed) noexcept
    {
      auto location = LaidOutAt(placed);
      if (placed.IsBox() && placed.Fragment->RareData().Unbroken)
      {
        location.MoveBy(placed.Fragment->RareData().Unbroken->BorderBox.Location());
      }
      return location;
    }

    KRYS_NODISCARD bool Holds(const layout::BoxFragment &around, const layout::BoxFragment &fragment) noexcept
    {
      return &around == &fragment
             || std::ranges::any_of(around.Children,
                                    [&](const layout::BoxFragment &child) { return Holds(child, fragment); });
    }

    /// @brief An absolutely positioned box, and where it is.
    struct AnchoredBox
    {
      const painting::FragmentPlacement &Placement;
      const layout::BoxFragment &Fragment;
      const layout::OutOfFlowPlacement &Placed;
      LayoutPoint Location;

      KRYS_NODISCARD const layout::Box &Box() const noexcept
      {
        return *Fragment.GeneratingBox;
      }

      KRYS_NODISCARD LayoutRect Area() const noexcept
      {
        return {Location - LayoutSize(Placed.Distances.Left(), Placed.Distances.Top()), Placed.AreaSize};
      }

      /// @brief Its containing block's padding box, less its scrollbars.
      KRYS_NODISCARD LayoutRect ContainingRect() const noexcept
      {
        const auto &containing = Box().OutOfFlowContainingBlock();
        const auto *element = Is<layout::InitialContainingBlock>(containing)
                                ? nullptr
                                : Placement.Tree().GeneratingElement(containing);
        const auto client = element ? painting::ClientBoxOf(Placement, *element) : null;
        if (!client)
        {
          return element ? LaidOutRectOf(Placement, *element).value_or(Area())
                         : Placement.Root().BorderBoxRect;
        }
        auto rect = *client;
        rect.MoveBy(UnbrokenAt(Placement.FragmentsOf(*element).front()));
        return rect;
      }

      /// @brief The same, or for what's in the page, as large as that is, as `position-area` has it.
      /// @see https://drafts.csswg.org/css-anchor-position-1/#position-area
      KRYS_NODISCARD LayoutRect ScrolledContainingRect() const noexcept
      {
        auto rect = ContainingRect();
        const auto &containing = Box().OutOfFlowContainingBlock();
        if (!Is<layout::InitialContainingBlock>(containing) || Box().IsFixedPositioned())
        {
          return rect;
        }
        const auto writingMode = containing.Style().GetWritingMode();
        for (const auto &child : Placement.Root().Children)
        {
          if (child.GeneratingBox->IsOutOfFlowPositioned())
          {
            continue;
          }
          const auto &margin = child.Margin;
          const auto width =
            child.BorderBoxRect.Width() + std::max(margin.Left() + margin.Right(), 0_lu) - rect.Width();
          const auto height =
            child.BorderBoxRect.Height() + std::max(margin.Top() + margin.Bottom(), 0_lu) - rect.Height();
          const auto wider = std::max(width, 0_lu);
          const auto taller = std::max(height, 0_lu);
          rect.Expand(wider, taller);
          rect.Move(writingMode.IsAnyLeftToRight() ? 0_lu : -wider,
                    writingMode.IsAnyTopToBottom() ? 0_lu : -taller);
        }
        return rect;
      }

      KRYS_NODISCARD LayoutRect MarginRect() const noexcept
      {
        const auto &margin = Fragment.Margin;
        const auto size = Fragment.BorderBoxRect.Size();
        return {Location.X() - margin.Left(), Location.Y() - margin.Top(),
                margin.Left() + size.Width() + margin.Right(),
                margin.Top() + size.Height() + margin.Bottom()};
      }
    };

    KRYS_NODISCARD Maybe<AnchoredBox> AnchoredBoxOf(const Element &element) noexcept
    {
      const auto *placement = PlacementFor(element);
      const auto fragments =
        placement ? placement->FragmentsOf(element) : Span<const painting::PlacedFragment> {};
      if (fragments.empty() || !fragments.front().IsBox())
      {
        return null;
      }
      const auto &fragment = *fragments.front().Fragment;
      if (!fragment.GeneratingBox->IsOutOfFlowPositioned() || !fragment.RareData().OutOfFlow)
      {
        return null;
      }
      return AnchoredBox {*placement, fragment, *fragment.RareData().OutOfFlow, LaidOutAt(fragments.front())};
    }

    KRYS_NODISCARD const layout::Box *BoxOf(const Element &element) noexcept
    {
      const auto *placement = PlacementFor(element);
      return placement ? placement->Tree().BoxOf(element) : nullptr;
    }

    KRYS_NODISCARD const layout::Box &ContainerOf(const layout::Box &box) noexcept
    {
      return box.IsOutOfFlowPositioned() ? static_cast<const layout::Box &>(box.OutOfFlowContainingBlock())
                                         : box.Parent();
    }

    KRYS_NODISCARD const layout::Box *TopLayerRootOf(const layout::Box &box) noexcept
    {
      for (const auto *ancestor = &box; !Is<layout::InitialContainingBlock>(*ancestor);
           ancestor = &ancestor->Parent())
      {
        if (painting::IsInTopLayer(*ancestor))
        {
          return ancestor;
        }
      }
      return nullptr;
    }

    KRYS_NODISCARD const layout::Box *ScrollerAround(const layout::Box &box) noexcept
    {
      for (const auto *ancestor = &box; !Is<layout::InitialContainingBlock>(*ancestor);)
      {
        ancestor = &ContainerOf(*ancestor);
        if (layout::IsStickyScrollContainer(*ancestor))
        {
          return ancestor;
        }
      }
      return nullptr;
    }

    /// @brief How much the insets of @p style take of an area of @p areaSize along @p axis, where one that's
    /// auto takes none.
    KRYS_NODISCARD LayoutUnit InsetsAlong(const ComputedStyle &style, LayoutSize areaSize,
                                          BoxAxis axis) noexcept
    {
      const auto isHorizontal = axis == BoxAxis::Horizontal;
      const auto basis = isHorizontal ? areaSize.Width() : areaSize.Height();
      const auto before = isHorizontal ? layout::BlockLayoutInset(style.Left(), basis, style)
                                       : layout::BlockLayoutInset(style.Top(), basis, style);
      const auto after = isHorizontal ? layout::BlockLayoutInset(style.Right(), basis, style)
                                      : layout::BlockLayoutInset(style.Bottom(), basis, style);
      return before.value_or(0_lu) + after.value_or(0_lu);
    }

    /// @brief Where @p anchor is if columns break the containing block of @p box around it, so that it's
    /// positioned as if they didn't, or null if they don't.
    KRYS_NODISCARD Maybe<LayoutRect> RectInSameColumns(const AnchoredBox &box, const Element &anchor,
                                                       const layout::Box &anchorBox) noexcept
    {
      const layout::Box &containing = box.Box().OutOfFlowContainingBlock();
      const auto *element = Is<layout::InitialContainingBlock>(containing)
                              ? nullptr
                              : box.Placement.Tree().GeneratingElement(containing);
      const auto pieces =
        element ? box.Placement.FragmentsOf(*element) : Span<const painting::PlacedFragment> {};
      if (pieces.empty() || !pieces.front().IsBox() || !pieces.front().Fragment->RareData().Unbroken)
      {
        return null;
      }
      for (const auto *ancestor = &anchorBox.Parent(); ancestor != &containing;
           ancestor = &ancestor->Parent())
      {
        if (Is<layout::InitialContainingBlock>(*ancestor) || computed::SpecifiesColumns(ancestor->Style()))
        {
          return null;
        }
      }
      const auto &first = box.Placement.FragmentsOf(anchor).front();
      const auto piece =
        std::ranges::find_if(pieces, [&](const painting::PlacedFragment &placed)
                             { return placed.IsBox() && Holds(*placed.Fragment, *first.Fragment); });
      if (piece == pieces.end())
      {
        return null;
      }
      return LayoutRect(UnbrokenAt(first) + ToLayoutSize(UnbrokenAt(pieces.front()))
                          - ToLayoutSize(UnbrokenAt(*piece)),
                        painting::OffsetSizeOf(box.Placement, anchor));
    }

    /// @brief Where @p anchor is from what @p box is positioned in, with how it's scrolled now.
    KRYS_NODISCARD Maybe<LayoutRect> AnchorRectFor(const AnchoredBox &box, const Element &anchor) noexcept
    {
      const auto *anchorBox = box.Placement.Tree().BoxOf(anchor);
      auto rect = anchorBox ? LaidOutRectOf(box.Placement, anchor) : null;
      if (rect)
      {
        if (const auto unbroken = RectInSameColumns(box, anchor, *anchorBox))
        {
          rect = unbroken;
        }
        rect->Move(-layout::ScrollBetweenAnchorAnd(box.Box(), *anchorBox, [&](const layout::Box &scroller)
                                                   { return box.Placement.ScrollOffsetOf(scroller); }));
      }
      return rect;
    }

    /// @brief What @p box, of @p element, is positioned in if it has @p style. It may have been laid out
    /// before its anchor was found.
    KRYS_NODISCARD LayoutRect AreaWith(const AnchoredBox &box, const Element &element,
                                       const ComputedStyle &style) noexcept
    {
      const auto positionArea = style.PositionArea().TryValue();
      const auto &containing = box.Box().OutOfFlowContainingBlock();
      if (!positionArea)
      {
        // FIXME: The grid area of one that had a `position-area`.
        return containing.IsGridFormattingContext() && box.Box().Style().PositionArea().IsNone()
                 ? box.Area()
                 : box.ContainingRect();
      }
      const auto area = box.ScrolledContainingRect();
      const auto *anchorElement = DefaultAnchorElementFor(element, style);
      const auto anchor = anchorElement ? AnchorRectFor(box, *anchorElement) : null;
      if (!anchor)
      {
        return area;
      }
      const auto writingMode = containing.Style().GetWritingMode();
      const auto used = ToUsed<used::PositionArea>(
        *positionArea, used::PositionAreaContext {writingMode, style.GetWritingMode()});
      const auto rangeAlong = [&](BoxAxis axis)
      {
        const auto rangeOf = [&](const LayoutRect &rect)
        {
          LayoutRange range;
          axis == BoxAxis::Horizontal ? range.Set(rect.X(), rect.Width())
                                      : range.Set(rect.Y(), rect.Height());
          return range;
        };
        return layout::PositionAreaRange(rangeOf(area), rangeOf(*anchor),
                                         layout::PhysicalPositionAreaTrack(used, axis, writingMode));
      };
      const auto across = rangeAlong(BoxAxis::Horizontal);
      const auto down = rangeAlong(BoxAxis::Vertical);
      return LayoutRect(across.Min(), down.Min(), across.Size(), down.Size());
    }
  }

  bool UsesBoxLayoutForAnchors(const Document &document) noexcept
  {
    return document.GetSettings().UsesBoxLayout;
  }

  Maybe<AnchoredGeometry> AnchoredGeometryOf(const Element &anchored, const Element &anchor) noexcept
  {
    const auto box = AnchoredBoxOf(anchored);
    const auto rect = box ? AnchorRectFor(*box, anchor) : null;
    if (!rect)
    {
      return null;
    }
    return AnchoredGeometry {AreaWith(*box, anchored, box->Box().Style()), *rect,
                             box->Box().OutOfFlowContainingBlock().Style().GetWritingMode()};
  }

  bool PrecedesInFlatTree(const Element &a, const Element &b) noexcept
  {
    const auto *pseudoA = DynamicDowncast<PseudoElement>(a);
    const auto *pseudoB = DynamicDowncast<PseudoElement>(b);
    const auto *elementA = pseudoA ? pseudoA->HostElement() : &a;
    const auto *elementB = pseudoB ? pseudoB->HostElement() : &b;
    if (!elementA || !elementB || &a == &b)
    {
      return false;
    }
    if (elementA == elementB)
    {
      return !pseudoA || (pseudoB && pseudoA->GetPseudoElementType() == PseudoElementType::Before);
    }
    const auto isAfterAllIn = [](const PseudoElement *pseudo, const Element &host, const Element &other)
    {
      if (!pseudo || pseudo->GetPseudoElementType() != PseudoElementType::After)
      {
        return false;
      }
      const auto *ancestor = &other;
      while (ancestor && ancestor != &host)
      {
        ancestor = ancestor->ParentElementInComposedTree();
      }
      return ancestor == &host;
    };
    if (isAfterAllIn(pseudoA, *elementA, *elementB))
    {
      return false;
    }
    return isAfterAllIn(pseudoB, *elementB, *elementA)
           || std::is_lt(dom::TreeOrder<dom::TreeType::ComposedTree>(*elementA, *elementB));
  }

  bool IsLaidOutBefore(const Element &anchor, const Element &anchored) noexcept
  {
    const auto *anchorBox = BoxOf(anchor);
    const auto *box = BoxOf(anchored);
    if (!anchorBox || !box || !box->IsOutOfFlowPositioned())
    {
      return false;
    }
    const auto &tree = PlacementFor(anchored)->Tree();
    const auto *root = TopLayerRootOf(*box);
    const auto *anchorRoot = TopLayerRootOf(*anchorBox);
    if (root != anchorRoot)
    {
      if (!root || !anchorRoot)
      {
        return root;
      }
      for (const auto &element : anchored.NodeDocument().TopLayerElements())
      {
        if (element.get() == tree.GeneratingElement(*root))
        {
          return false;
        }
        if (element.get() == tree.GeneratingElement(*anchorRoot))
        {
          return true;
        }
      }
      return false;
    }
    // What the anchor is in, in the same containing block: unless that's out of flow, it's laid out first.
    const layout::Box &containing = box->OutOfFlowContainingBlock();
    const auto *outermost = anchorBox;
    while (!Is<layout::InitialContainingBlock>(*outermost) && &ContainerOf(*outermost) != &containing)
    {
      outermost = &ContainerOf(*outermost);
    }
    if (Is<layout::InitialContainingBlock>(*outermost))
    {
      return false;
    }
    if (!outermost->IsOutOfFlowPositioned())
    {
      return true;
    }
    const auto *element = tree.GeneratingElement(*outermost);
    return element && PrecedesInFlatTree(*element, anchored);
  }

  bool AreInSameScroller(const Element &a, const Element &b) noexcept
  {
    const auto *boxA = BoxOf(a);
    const auto *boxB = BoxOf(b);
    return boxA && boxB && ScrollerAround(*boxA) == ScrollerAround(*boxB);
  }

  bool OverflowsItsArea(const Element &anchored) noexcept
  {
    const auto box = AnchoredBoxOf(anchored);
    if (!box)
    {
      return false;
    }
    const auto &style = box->Box().Style();
    const auto isHorizontalFlow =
      box->Box().OutOfFlowContainingBlock().Style().GetWritingMode().IsHorizontal();
    const auto *anchor = DefaultAnchorElementFor(anchored, style);
    const auto margins = box->MarginRect().Size();
    const auto &distances = box->Placed.Distances;
    const auto &margin = box->Fragment.Margin;
    const auto overflows = [&](BoxAxis axis)
    {
      const auto isHorizontal = axis == BoxAxis::Horizontal;
      const auto isCentred = isHorizontal == isHorizontalFlow ? style.JustifySelf().IsAnchorCenter()
                                                              : style.AlignSelf().IsAnchorCenter();
      const auto isAnchored = anchor && (isCentred || !style.PositionArea().IsNone());
      const auto isStatic = !isAnchored
                            && (isHorizontal ? style.Left().IsAuto() && style.Right().IsAuto()
                                             : style.Top().IsAuto() && style.Bottom().IsAuto());
      // From its static position it has what's left of its containing block.
      // FIXME: Right to left, that's what's before it.
      const auto insets = !isStatic      ? InsetsAlong(style, box->Placed.AreaSize, axis)
                          : isHorizontal ? distances.Left() - margin.Left()
                                         : distances.Top() - margin.Top();
      return isHorizontal ? box->Placed.AreaSize.Width() - insets < margins.Width()
                          : box->Placed.AreaSize.Height() - insets < margins.Height();
    };
    return overflows(BoxAxis::Horizontal) || overflows(BoxAxis::Vertical);
  }

  bool HasFollowedOutOfContainingBlock(const Element &anchored) noexcept
  {
    const auto box = AnchoredBoxOf(anchored);
    if (!box)
    {
      return false;
    }
    const auto laidOut = box->MarginRect();
    auto rect = laidOut;
    rect.Move(box->Placement.FragmentsOf(anchored).front().StickyOffset);
    // It may have been laid out past it.
    const auto containing = box->ContainingRect();
    return rect.X() < std::min(containing.X(), laidOut.X())
           || rect.Y() < std::min(containing.Y(), laidOut.Y())
           || rect.MaxX() > std::max(containing.MaxX(), laidOut.MaxX())
           || rect.MaxY() > std::max(containing.MaxY(), laidOut.MaxY());
  }

  LayoutUnit InsetModifiedSizeWith(const Element &anchored, const ComputedStyle &style, BoxAxis axis) noexcept
  {
    const auto box = AnchoredBoxOf(anchored);
    if (!box)
    {
      return {};
    }
    const auto area = AreaWith(*box, anchored, style);
    return (axis == BoxAxis::Horizontal ? area.Width() : area.Height())
           - InsetsAlong(style, area.Size(), axis);
  }

  Maybe<LayoutSize> ScrollbarSpaceAround(const Element &anchored) noexcept
  {
    const auto box = AnchoredBoxOf(anchored);
    if (!box)
    {
      return null;
    }
    const auto &containing = box->Box().OutOfFlowContainingBlock();
    if (Is<layout::InitialContainingBlock>(containing))
    {
      return box->Placement.Root().BorderBoxRect.Size();
    }
    const auto *element = box->Placement.Tree().GeneratingElement(containing);
    const auto *fragment =
      element && containing.IsScrollContainer() ? painting::BoxFragmentOf(box->Placement, *element) : nullptr;
    if (!fragment)
    {
      return null;
    }
    const auto &scrollbars = fragment->ScrollbarSpace;
    return LayoutSize(scrollbars.Left() + scrollbars.Right(), scrollbars.Top() + scrollbars.Bottom());
  }

  bool IsDefaultAnchorHidden(const Element &anchored) noexcept
  {
    // Anchors may be anchored in a ring.
    SmallList<const Element *, 4> seen;
    for (const auto *element = &anchored; std::ranges::find(seen, element) == seen.end();)
    {
      seen.push_back(element);
      const auto box = AnchoredBoxOf(*element);
      const auto *anchor = box ? DefaultAnchorElementFor(*element, box->Box().Style()) : nullptr;
      const auto fragments =
        anchor ? box->Placement.FragmentsOf(*anchor) : Span<const painting::PlacedFragment> {};
      if (fragments.empty())
      {
        return false;
      }
      const auto *anchorStyle = anchor->BoxStyle();
      if (anchorStyle && used::Visibility(*anchorStyle) == computed::Visibility::Hidden)
      {
        return true;
      }
      // "An anchor box anchor is clipped by intervening boxes relative to a positioned box abspos relying on
      // it if anchor's ink overflow rectangle is fully clipped by a box which is an ancestor of anchor but a
      // descendant of abspos's containing block."
      // FIXME: Its ink overflow: this is its border box.
      const layout::Box &containing = box->Box().OutOfFlowContainingBlock();
      const auto isBetween = [&](const layout::Box &clipping)
      {
        for (const auto *ancestor = &clipping; !Is<layout::InitialContainingBlock>(*ancestor);)
        {
          ancestor = &ContainerOf(*ancestor);
          if (ancestor == &containing)
          {
            return true;
          }
        }
        return false;
      };
      const auto isClipped = [&](const painting::PlacedFragment &placed)
      {
        const auto left =
          box->Placement.ClippedRectOf(placed, placed.Rect, nullptr,
                                       [&](const painting::FragmentOverflowClip &clip)
                                       {
                                         constexpr auto Far = 1e7f;
                                         return isBetween(*clip.Box)
                                                  ? RectF(painting::FragmentOverflowClipRect(clip))
                                                  : RectF(-Far, -Far, 2 * Far, 2 * Far);
                                       });
        return !left || (left->IsEmpty() && !placed.Rect.IsEmpty());
      };
      if (std::ranges::all_of(fragments, isClipped))
      {
        return true;
      }
      element = anchor;
    }
    return false;
  }

  Maybe<AnchorPlace> AnchorPlaceOf(const Element &anchor) noexcept
  {
    const auto *placement = PlacementFor(anchor);
    const auto rect = placement ? LaidOutRectOf(*placement, anchor) : null;
    const auto *box = placement ? placement->Tree().BoxOf(anchor) : nullptr;
    if (!rect || !box)
    {
      return null;
    }
    auto place = AnchorPlace {.Rect = *rect};
    for (const auto *ancestor = box; !Is<layout::InitialContainingBlock>(*ancestor);)
    {
      ancestor = &ContainerOf(*ancestor);
      if (Is<layout::InitialContainingBlock>(*ancestor))
      {
        place.ContainingBlockSizes.push_back(placement->Root().BorderBoxRect.Size());
      }
      else if (ancestor->IsContainingBlockForOutOfFlowPosition())
      {
        const auto *element = placement->Tree().GeneratingElement(*ancestor);
        const auto size = element ? painting::ContentSizeOf(*placement, *element) : null;
        place.ContainingBlockSizes.push_back(size.value_or(LayoutSize {}));
      }
    }
    return place;
  }
}
