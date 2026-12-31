#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxSizing.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::layout
{
  LayoutSize RelativePositionOffset(const Box &box, LayoutUnit containingBlockWidth,
                                    Maybe<LayoutUnit> containingBlockHeight, bool isOnFirstLine) noexcept
  {
    // A text box's first-line style is a copy of its parent's, which moves with its parent.
    const auto &style =
      isOnFirstLine && box.IsInlineBox() && !box.IsInlineTextBox() ? box.FirstLineStyle() : box.Style();
    // A sticky box's offset depends on where everything ends up, so it's applied once layout is done.
    if (style.Position() != css::computed::PositionType::Relative)
    {
      return {};
    }
    auto left = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::LogicalLeft),
                                 containingBlockWidth, style);
    auto right = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::LogicalRight),
                                  containingBlockWidth, style);
    auto top = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::BlockStart),
                                containingBlockHeight, style);
    auto bottom = BlockLayoutInset(BlockLayoutLogicalInset(box, style, LogicalBoxSide::BlockEnd),
                                   containingBlockHeight, style);
    return {left ? *left : right ? -*right : 0_lu, top ? *top : bottom ? -*bottom : 0_lu};
  }

  const Box &ContainingFragmentBoxOf(const Box &box) noexcept
  {
    const Box *containing = &box.OutOfFlowContainingBlock();
    while (containing->IsInlineBox() && !Is<InitialContainingBlock>(*containing))
    {
      containing = &containing->Parent();
    }
    return *containing;
  }

  LayoutRange PositionAreaRange(LayoutRange range, LayoutRange anchor,
                                css::computed::PositionAreaTrack track) noexcept
  {
    switch (track)
    {
      case css::computed::PositionAreaTrack::Start: range.ShiftMaxEdgeTo(anchor.Min()); break;
      case css::computed::PositionAreaTrack::SpanStart:
        range.ShiftMaxEdgeTo(anchor.Max());
        range.CapMinEdgeTo(anchor.Min());
        break;
      case css::computed::PositionAreaTrack::End: range.ShiftMinEdgeTo(anchor.Max()); break;
      case css::computed::PositionAreaTrack::SpanEnd:
        range.ShiftMinEdgeTo(anchor.Min());
        range.FloorMaxEdgeTo(anchor.Max());
        break;
      case css::computed::PositionAreaTrack::Center: return anchor;
      case css::computed::PositionAreaTrack::SpanAll:
        range.CapMinEdgeTo(anchor.Min());
        range.FloorMaxEdgeTo(anchor.Max());
        break;
    }
    return range;
  }

  css::computed::PositionAreaTrack PhysicalPositionAreaTrack(const css::used::PositionArea &area,
                                                             BoxAxis axis,
                                                             WritingMode containingWritingMode) noexcept
  {
    const auto track = area.Track(axis);
    if (axis != BoxAxis::Horizontal || !containingWritingMode.IsVertical()
        || !containingWritingMode.IsBlockFlipped())
    {
      return track;
    }
    // It's from where the containing block's blocks start.
    using enum css::computed::PositionAreaTrack;
    return track == Start       ? End
           : track == End       ? Start
           : track == SpanStart ? SpanEnd
           : track == SpanEnd   ? SpanStart
                                : track;
  }

  bool IsStickyScrollContainer(const Box &box) noexcept
  {
    if (Is<InitialContainingBlock>(box) || box.IsDocumentBox() || box.PropagatesOverflowToViewport())
    {
      return false;
    }
    auto scrolls = [](css::computed::Overflow overflow)
    {
      return overflow != css::computed::Overflow::Visible && overflow != css::computed::Overflow::Clip;
    };
    return scrolls(box.Style().OverflowX()) || scrolls(box.Style().OverflowY());
  }

  bool IsStickyContainingBlock(const Box &box) noexcept
  {
    return Is<InitialContainingBlock>(box)
           || (!box.IsAnonymous() && !box.IsInlineBox() && (!box.IsInternalTableBox() || box.IsTableCell()));
  }

  LayoutRect StickyPositionLimits(const BoxFragment &fragment, bool isScrollContainer) noexcept
  {
    const auto &content = fragment.ContentBoxRect;
    auto isCell = fragment.GeneratingBox->IsTableCell();
    if (!isScrollContainer && !isCell)
    {
      return content;
    }
    auto flowWritingMode = BlockLayoutFlowWritingMode(*fragment.GeneratingBox);
    auto edges = ResolveBlockLayoutBoxEdges(*fragment.GeneratingBox, 0_lu);
    auto border = BlockLayoutPhysicalEdges(
      {edges.Border.Top, edges.Border.Right, edges.Border.Bottom, edges.Border.Left}, flowWritingMode);
    if (!isScrollContainer)
    {
      // A cell's content box is as high as its content, which goes anywhere in it: its row is higher.
      // FIXME: Its percentage padding.
      border = fragment.RareData().CollapsedBorder.value_or(border);
      auto padding = BlockLayoutPhysicalEdges(
        {edges.Padding.Top, edges.Padding.Right, edges.Padding.Bottom, edges.Padding.Left}, flowWritingMode);
      auto cell = LayoutRect({}, fragment.BorderBoxRect.Size());
      cell.Move(border.Left() + padding.Left(), border.Top() + padding.Top());
      cell.Contract({border.Left() + border.Right() + padding.Left() + padding.Right(),
                     border.Top() + border.Bottom() + padding.Top() + padding.Bottom()});
      return cell;
    }
    const auto &scrollbars = fragment.ScrollbarSpace;
    auto size = fragment.BorderBoxRect.Size();
    auto left = content.X() - border.Left() - scrollbars.Left();
    auto top = content.Y() - border.Top() - scrollbars.Top();
    auto right = size.Width() - border.Right() - scrollbars.Right() - content.MaxX();
    auto bottom = size.Height() - border.Bottom() - scrollbars.Bottom() - content.MaxY();
    const auto &overflow = fragment.ScrollableOverflow;
    return {overflow.X() + left, overflow.Y() + top, overflow.Width() - left - right,
            overflow.Height() - top - bottom};
  }

  RectEdges<LayoutUnit> StickyPositionMargin(const Box &box, const LayoutSize &containingBlock) noexcept
  {
    // The fragments are physical by now, and so its margins are taken.
    auto flowWritingMode = BlockLayoutFlowWritingMode(box);
    auto margin = ResolveBlockLayoutBoxEdges(box, flowWritingMode.IsVertical() ? containingBlock.Height()
                                                                               : containingBlock.Width())
                    .Margin;
    return BlockLayoutPhysicalEdges({margin.Top, margin.Right, margin.Bottom, margin.Left}, flowWritingMode);
  }

  LayoutSize StickyPositionOffset(const Box &box, const LayoutRect &borderBox,
                                  Span<const StickyAncestor> ancestors, const LayoutRect &viewport) noexcept
  {
    const StickyAncestor *containingBlock = nullptr;
    const StickyAncestor *scrollContainer = nullptr;
    // What's between an absolutely positioned box and its containing block doesn't scroll it.
    const Box *next = nullptr;
    for (auto it = ancestors.rbegin(); it != ancestors.rend(); ++it)
    {
      const auto &ancestorBox = *it->Fragment->GeneratingBox;
      if (next && next != &ancestorBox)
      {
        continue;
      }
      next = ancestorBox.IsOutOfFlowPositioned() ? &ContainingFragmentBoxOf(ancestorBox) : nullptr;
      if (!containingBlock && IsStickyContainingBlock(ancestorBox))
      {
        containingBlock = &*it;
      }
      if (IsStickyScrollContainer(ancestorBox))
      {
        scrollContainer = &*it;
        break;
      }
    }
    if (!containingBlock)
    {
      containingBlock = scrollContainer ? scrollContainer : &ancestors.front();
    }
    auto contentBox = [](const StickyAncestor &ancestor)
    {
      auto rect = ancestor.Fragment->ContentBoxRect;
      rect.MoveBy(ancestor.BorderBox.Location());
      return rect;
    };
    auto scrollport = scrollContainer ? contentBox(*scrollContainer) : viewport;

    auto limits = StickyPositionLimits(*containingBlock->Fragment, containingBlock == scrollContainer);
    limits.MoveBy(containingBlock->BorderBox.Location() - containingBlock->Scrolled);
    const auto &style = box.Style();
    auto margin = StickyPositionMargin(box, containingBlock->Fragment->ContentBoxRect.Size());
    limits = LayoutRect(limits.X() + margin.Left(), limits.Y() + margin.Top(),
                        limits.Width() - margin.Left() - margin.Right(),
                        limits.Height() - margin.Top() - margin.Bottom());

    auto left = BlockLayoutInset(style.Left(), scrollport.Width(), style);
    auto right = BlockLayoutInset(style.Right(), scrollport.Width(), style);
    auto top = BlockLayoutInset(style.Top(), scrollport.Height(), style);
    auto bottom = BlockLayoutInset(style.Bottom(), scrollport.Height(), style);
    if (left && right && borderBox.Width() > scrollport.Width() - *left - *right)
    {
      auto excess = borderBox.Width() - (scrollport.Width() - *left - *right);
      if (style.GetWritingMode().IsAnyLeftToRight())
      {
        *right -= excess;
      }
      else
      {
        *left -= excess;
      }
    }
    if (top && bottom && borderBox.Height() > scrollport.Height() - *top - *bottom)
    {
      auto excess = borderBox.Height() - (scrollport.Height() - *top - *bottom);
      if (style.GetWritingMode().IsAnyTopToBottom())
      {
        *bottom -= excess;
      }
      else
      {
        *top -= excess;
      }
    }

    // Each side moves the box back from the scrollport's edge, as far as its containing block lets it.
    auto offset = LayoutSize {};
    if (right)
    {
      offset.Expand(std::max(std::min(0_lu, scrollport.MaxX() - *right - borderBox.MaxX()),
                             std::min(0_lu, limits.X() - borderBox.X())),
                    0_lu);
    }
    if (left)
    {
      offset.Expand(std::min(std::max(0_lu, scrollport.X() + *left - borderBox.X()),
                             std::max(0_lu, limits.MaxX() - borderBox.MaxX())),
                    0_lu);
    }
    if (bottom)
    {
      offset.Expand(0_lu, std::max(std::min(0_lu, scrollport.MaxY() - *bottom - borderBox.MaxY()),
                                   std::min(0_lu, limits.Y() - borderBox.Y())));
    }
    if (top)
    {
      offset.Expand(0_lu, std::min(std::max(0_lu, scrollport.Y() + *top - borderBox.Y()),
                                   std::max(0_lu, limits.MaxY() - borderBox.MaxY())));
    }
    return offset;
  }

  void ApplyStickyInlineOffsets(BoxFragment &fragment, Span<const StickyAncestor> ancestors,
                                const LayoutRect &viewport) noexcept
  {
    List<const Box *> stickyBoxes;
    for (const auto &line : fragment.Lines)
    {
      for (const auto &item : line.Items)
      {
        if (item.GeneratingBox->IsInlineBox() && item.GeneratingBox->IsStickyPositioned()
            && std::ranges::find(stickyBoxes, item.GeneratingBox.get()) == stickyBoxes.end())
        {
          stickyBoxes.push_back(item.GeneratingBox.get());
        }
      }
    }
    // An inline box's first fragment comes before what's in it, so outer boxes move first.
    for (const auto *stickyBox : stickyBoxes)
    {
      auto isIn = [&](const Box &box)
      {
        for (const auto *ancestor = &box;; ancestor = &ancestor->Parent())
        {
          if (ancestor == stickyBox)
          {
            return true;
          }
          if (ancestor == fragment.GeneratingBox.get() || Is<InitialContainingBlock>(*ancestor))
          {
            return false;
          }
        }
      };
      Maybe<LayoutRect> bounds;
      for (const auto &line : fragment.Lines)
      {
        for (const auto &item : line.Items)
        {
          if (item.GeneratingBox.get() == stickyBox)
          {
            if (bounds)
            {
              bounds->UniteEvenIfEmpty(item.Rect);
            }
            else
            {
              bounds = item.Rect;
            }
          }
        }
      }
      bounds->MoveBy(ancestors.back().BorderBox.Location() - ancestors.back().Scrolled);
      auto offset = StickyPositionOffset(*stickyBox, *bounds, ancestors, viewport);
      if (offset.IsZero())
      {
        continue;
      }
      for (auto &line : fragment.Lines)
      {
        for (auto &item : line.Items)
        {
          if (isIn(*item.GeneratingBox))
          {
            item.Rect.Move(offset);
            item.StickyOffset += offset;
            item.InkOverflow.Move(offset);
            item.TextLeft += offset.Width().ToFloat();
            item.TextTop += offset.Height().ToFloat();
            auto alongLine = fragment.GeneratingBox->Style().GetWritingMode().IsVertical() ? offset.Height()
                                                                                           : offset.Width();
            item.LineLeft += alongLine.ToFloat();
            item.LineRight += alongLine.ToFloat();
          }
        }
      }
      // Of the absolutely positioned boxes in it, those it contains move with it.
      for (auto &child : fragment.Children)
      {
        const auto &childBox = *child.GeneratingBox;
        if (isIn(childBox.IsOutOfFlowPositioned() ? childBox.OutOfFlowContainingBlock() : childBox))
        {
          child.BorderBoxRect.Move(offset);
          child.StickyOffset += offset;
        }
      }
    }
  }

  namespace
  {
    /// @brief Moves @p childBox, where @p child is in the view if everything in @p ancestors scrolls it, back
    /// by what doesn't, if it's out of flow.
    void MoveOutOfFlowBack(const BoxFragment &child, LayoutRect &childBox,
                           Span<const StickyAncestor> ancestors) noexcept
    {
      const auto &box = *child.GeneratingBox;
      if (!box.IsOutOfFlowPositioned())
      {
        return;
      }
      // What's between it and its containing block doesn't scroll it, nor does the viewport if it's fixed
      // to that.
      const auto &containing = ContainingFragmentBoxOf(box);
      for (auto it = ancestors.rbegin(); it != ancestors.rend(); ++it)
      {
        auto isContaining = it->Fragment->GeneratingBox.get() == &containing;
        if (!isContaining || (box.IsFixedPositioned() && Is<InitialContainingBlock>(containing)))
        {
          childBox.Move(it->Scrolled);
        }
        if (isContaining)
        {
          break;
        }
      }
    }
  }

  void ApplyStickyOffsets(BoxFragment &fragment, const LayoutRect &borderBox, StickyAncestors &ancestors,
                          const LayoutRect &viewport,
                          const Func<LayoutSize(const Box &)> &scrollOffset) noexcept
  {
    auto scrolled = scrollOffset ? scrollOffset(*fragment.GeneratingBox) : LayoutSize {};
    ancestors.push_back({&fragment, borderBox, scrolled});
    if (!fragment.Lines.empty())
    {
      ApplyStickyInlineOffsets(fragment, ancestors, viewport);
    }
    for (auto &child : fragment.Children)
    {
      auto childBox = child.BorderBoxRect;
      childBox.MoveBy(borderBox.Location() - scrolled);
      MoveOutOfFlowBack(child, childBox, ancestors);
      if (child.GeneratingBox->IsStickyPositioned() && !child.GeneratingBox->IsInlineBox())
      {
        auto offset = StickyPositionOffset(*child.GeneratingBox, childBox, ancestors, viewport);
        child.BorderBoxRect.Move(offset);
        child.StickyOffset += offset;
        childBox.Move(offset);
      }
      ApplyStickyOffsets(child, childBox, ancestors, viewport, scrollOffset);
    }
    ancestors.pop_back();
  }

  bool FindStickyOffsets(const BoxFragment &fragment, const LayoutRect &borderBox, StickyAncestors &ancestors,
                         const LayoutRect &viewport, const Func<LayoutSize(const Box &)> &scrollOffset,
                         StickyOffsets &offsets) noexcept
  {
    if (fragment.HoldsOnlyFlow)
    {
      return true;
    }
    for (const auto &line : fragment.Lines)
    {
      if (line.HoldsLayers
          && std::ranges::any_of(
            line.Items, [](const InlineFragment &item)
            { return item.GeneratingBox->IsInlineBox() && item.GeneratingBox->IsStickyPositioned(); }))
      {
        return false;
      }
    }
    const auto scrolled = scrollOffset(*fragment.GeneratingBox);
    ancestors.push_back({&fragment, borderBox, scrolled});
    auto isAll = true;
    for (const auto &child : fragment.Children)
    {
      if (child.HoldsOnlyFlow && !child.GeneratingBox->IsStickyPositioned())
      {
        continue;
      }
      auto childBox = child.BorderBoxRect;
      childBox.MoveBy(borderBox.Location() - scrolled);
      MoveOutOfFlowBack(child, childBox, ancestors);
      if (child.GeneratingBox->IsStickyPositioned() && !child.GeneratingBox->IsInlineBox())
      {
        const auto offset = StickyPositionOffset(*child.GeneratingBox, childBox, ancestors, viewport);
        offsets.insert_or_assign(&child, offset);
        childBox.Move(offset);
      }
      if (!FindStickyOffsets(child, childBox, ancestors, viewport, scrollOffset, offsets))
      {
        isAll = false;
        break;
      }
    }
    ancestors.pop_back();
    return isAll;
  }
}
