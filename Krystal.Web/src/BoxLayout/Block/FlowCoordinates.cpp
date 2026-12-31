#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/Table/CollapsedBorder.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"

namespace krys::web::layout
{
  BoxSide BlockLayoutPhysicalSide(WritingMode writingMode, LogicalBoxSide side) noexcept
  {
    if (!writingMode.IsLogicalLeftLineLeft())
    {
      if (side == LogicalBoxSide::LogicalLeft)
      {
        side = LogicalBoxSide::LogicalRight;
      }
      else if (side == LogicalBoxSide::LogicalRight)
      {
        side = LogicalBoxSide::LogicalLeft;
      }
    }
    return MapSideLogicalToPhysical(writingMode, side);
  }

  BlockLayoutEdges BlockLayoutLogicalEdges(const BlockLayoutEdges &physical, WritingMode writingMode) noexcept
  {
    auto side = [&](LogicalBoxSide logicalSide)
    {
      switch (BlockLayoutPhysicalSide(writingMode, logicalSide))
      {
        case BoxSide::Top:    return physical.Top;
        case BoxSide::Right:  return physical.Right;
        case BoxSide::Bottom: return physical.Bottom;
        case BoxSide::Left:   return physical.Left;
      }
      return 0_lu;
    };
    return {side(LogicalBoxSide::BlockStart), side(LogicalBoxSide::LogicalRight),
            side(LogicalBoxSide::BlockEnd), side(LogicalBoxSide::LogicalLeft)};
  }

  LayoutRect BlockLayoutPhysicalRect(const LayoutRect &rect, WritingMode writingMode,
                                     LayoutSize physicalSize) noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsBlockFlipped()
               ? LayoutRect(rect.X(), physicalSize.Height() - rect.MaxY(), rect.Width(), rect.Height())
               : rect;
    }
    auto x = writingMode.IsBlockFlipped() ? physicalSize.Width() - rect.MaxY() : rect.Y();
    auto y = writingMode.IsLogicalLeftLineLeft() ? rect.X() : physicalSize.Height() - rect.MaxX();
    return LayoutRect(x, y, rect.Height(), rect.Width());
  }

  LayoutRect BlockLayoutLogicalRect(const LayoutRect &rect, WritingMode writingMode,
                                    LayoutSize physicalSize) noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsBlockFlipped()
               ? LayoutRect(rect.X(), physicalSize.Height() - rect.MaxY(), rect.Width(), rect.Height())
               : rect;
    }
    auto x = writingMode.IsLogicalLeftLineLeft() ? rect.Y() : physicalSize.Height() - rect.MaxY();
    auto y = writingMode.IsBlockFlipped() ? physicalSize.Width() - rect.MaxX() : rect.X();
    return LayoutRect(x, y, rect.Height(), rect.Width());
  }

  LayoutRect BlockLayoutRectInFlow(const LayoutRect &rect, WritingMode writingMode,
                                   WritingMode flowWritingMode, LayoutSize size) noexcept
  {
    if (writingMode == flowWritingMode)
    {
      return rect;
    }
    auto physicalSize = writingMode.IsVertical() ? size.TransposedSize() : size;
    return BlockLayoutLogicalRect(BlockLayoutPhysicalRect(rect, writingMode, physicalSize), flowWritingMode,
                                  physicalSize);
  }

  RectEdges<LayoutUnit> BlockLayoutPhysicalEdges(const RectEdges<LayoutUnit> &logical,
                                                 WritingMode writingMode) noexcept
  {
    auto physical = RectEdges<LayoutUnit> {};
    physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::BlockStart)] = logical.Top();
    physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::LogicalRight)] = logical.Right();
    physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::BlockEnd)] = logical.Bottom();
    physical[BlockLayoutPhysicalSide(writingMode, LogicalBoxSide::LogicalLeft)] = logical.Left();
    return physical;
  }

  WritingMode BlockLayoutParentWritingMode(const Box &box) noexcept
  {
    const auto &parent = box.Parent();
    return Is<InitialContainingBlock>(parent) ? box.Style().GetWritingMode()
                                              : parent.Style().GetWritingMode();
  }

  WritingMode BlockLayoutFlowWritingMode(const Box &box) noexcept
  {
    const auto &parent = box.Parent();
    auto writingMode = box.Style().GetWritingMode();
    if (Is<InitialContainingBlock>(parent))
    {
      return writingMode;
    }
    auto parentWritingMode = parent.Style().GetWritingMode();
    return box.IsOutOfFlowPositioned() && writingMode.IsVertical() != parentWritingMode.IsVertical()
             ? writingMode
             : parentWritingMode;
  }

  void ConvertBlockLayoutFragmentToPhysical(BoxFragment &fragment, WritingMode writingMode) noexcept
  {
    // What was moved from the last layout has been, and is all in horizontal text.
    const auto *element = DynamicDowncast<ElementBox>(*fragment.GeneratingBox);
    if (const auto *cached = element ? element->ExistingCachedLayout() : nullptr; cached && cached->IsTaken)
    {
      return;
    }
    auto size = fragment.BorderBoxRect.Size();
    auto physical = [&](const LayoutRect &rect)
    {
      return BlockLayoutPhysicalRect(rect, writingMode, size);
    };
    fragment.ContentBoxRect = physical(fragment.ContentBoxRect);
    fragment.ScrollableOverflow = physical(fragment.ScrollableOverflow);
    fragment.ScrollbarSpace = BlockLayoutPhysicalEdges(fragment.ScrollbarSpace, writingMode);
    if (fragment.HasRareData())
    {
      auto &rare = fragment.EnsureRareData();
      if (rare.Unbroken)
      {
        rare.Unbroken->BorderBox = physical(rare.Unbroken->BorderBox);
        rare.Unbroken->ContentBox = physical(rare.Unbroken->ContentBox);
      }
      if (rare.DecorationRect)
      {
        rare.DecorationRect = physical(*rare.DecorationRect);
      }
      if (rare.LegendGap)
      {
        rare.LegendGap = physical(*rare.LegendGap);
      }
      rare.LegendSpace = BlockLayoutPhysicalEdges(rare.LegendSpace, writingMode);
      if (rare.CollapsedBorder)
      {
        rare.CollapsedBorder = BlockLayoutPhysicalEdges(*rare.CollapsedBorder, writingMode);
      }
      if (rare.CellsBackgroundRect)
      {
        rare.CellsBackgroundRect = physical(*rare.CellsBackgroundRect);
      }
      for (auto &column : rare.TableColumns)
      {
        column.Rect = physical(column.Rect);
      }
      for (auto &line : rare.CollapsedBorders)
      {
        line.Rect = physical(line.Rect);
        auto logicalSide = line.Side == BoxSide::Top      ? LogicalBoxSide::BlockStart
                           : line.Side == BoxSide::Right  ? LogicalBoxSide::LogicalRight
                           : line.Side == BoxSide::Bottom ? LogicalBoxSide::BlockEnd
                                                          : LogicalBoxSide::LogicalLeft;
        line.Side = BlockLayoutPhysicalSide(writingMode, logicalSide);
      }
    }
    for (auto &line : fragment.Lines)
    {
      auto content = physical(LayoutRect(0_lu, line.ContentTop, 0_lu, line.ContentBottom - line.ContentTop));
      line.ContentTop = writingMode.IsVertical() ? content.X() : content.Y();
      line.ContentBottom = writingMode.IsVertical() ? content.MaxX() : content.MaxY();
      line.LineBoxRect = physical(line.LineBoxRect);
      line.RootInlineBoxRect = physical(line.RootInlineBoxRect);
      line.ScrollableOverflow = physical(line.ScrollableOverflow);
      if (line.EllipsisRect)
      {
        line.EllipsisRect = physical(*line.EllipsisRect);
      }
      for (auto &item : line.Items)
      {
        // Text is painted from where it is between layout units, as the render tree paints it from its
        // display boxes, so its origin is mapped as a rect is, in floats.
        auto textWidth = item.Rect.Width().ToFloat();
        auto textHeight = item.Rect.Height().ToFloat();
        item.Rect = physical(item.Rect);
        item.InkOverflow = physical(item.InkOverflow);
        // Along the line from its physical left or top.
        if (writingMode.IsInlineFlipped() && writingMode.IsVertical())
        {
          auto lineSize = size.Height().ToFloat();
          auto left = item.LineLeft;
          item.LineLeft = lineSize - item.LineRight;
          item.LineRight = lineSize - left;
        }
        if (writingMode.IsVertical())
        {
          auto left = item.TextLeft;
          auto top = item.TextTop;
          item.TextLeft = writingMode.IsBlockFlipped() ? size.Width().ToFloat() - (top + textHeight) : top;
          item.TextTop =
            writingMode.IsLogicalLeftLineLeft() ? left : size.Height().ToFloat() - (left + textWidth);
        }
      }
    }
    for (auto &child : fragment.Children)
    {
      child.BorderBoxRect = physical(child.BorderBoxRect);
      // Its margins are on the sides of the flow it's in.
      child.Margin = BlockLayoutPhysicalEdges(child.Margin, BlockLayoutFlowWritingMode(*child.GeneratingBox));
      if (child.RareData().OutOfFlow)
      {
        auto &placement = *child.EnsureRareData().OutOfFlow;
        placement.Distances = BlockLayoutPhysicalEdges(placement.Distances, writingMode);
        if (writingMode.IsVertical())
        {
          placement.AreaSize = placement.AreaSize.TransposedSize();
        }
      }
      ConvertBlockLayoutFragmentToPhysical(child, child.GeneratingBox->Style().GetWritingMode());
    }
  }

  bool BlockLayoutIsOrthogonal(const Box &box) noexcept
  {
    return (box.HasVerticalText() || box.Parent().HasVerticalText())
           && box.HasVerticalText() != BlockLayoutFlowWritingMode(box).IsVertical();
  }

  BlockLayoutEdges BlockLayoutEdgesInFlow(const BlockLayoutEdges &edges, WritingMode writingMode,
                                          WritingMode flowWritingMode) noexcept
  {
    auto physical = BlockLayoutPhysicalEdges({edges.Top, edges.Right, edges.Bottom, edges.Left}, writingMode);
    return BlockLayoutLogicalEdges({physical.Top(), physical.Right(), physical.Bottom(), physical.Left()},
                                   flowWritingMode);
  }

  BlockLayoutEdges BlockLayoutEdgesOnFlowSides(const Box &box, const BlockLayoutEdges &edges) noexcept
  {
    return BlockLayoutIsOrthogonal(box)
             ? BlockLayoutEdgesInFlow(edges, box.Style().GetWritingMode(), BlockLayoutFlowWritingMode(box))
             : edges;
  }

  const css::computed::PreferredSize &BlockLayoutFlowWidth(const Box &box) noexcept
  {
    return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalHeight() : box.Style().LogicalWidth();
  }

  const css::computed::PreferredSize &BlockLayoutFlowHeight(const Box &box) noexcept
  {
    return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalWidth() : box.Style().LogicalHeight();
  }

  const css::computed::MinimumSize &BlockLayoutFlowMinWidth(const Box &box) noexcept
  {
    return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMinHeight() : box.Style().LogicalMinWidth();
  }

  const css::computed::MinimumSize &BlockLayoutFlowMinHeight(const Box &box) noexcept
  {
    return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMinWidth() : box.Style().LogicalMinHeight();
  }

  const css::computed::MaximumSize &BlockLayoutFlowMaxWidth(const Box &box) noexcept
  {
    return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMaxHeight() : box.Style().LogicalMaxWidth();
  }

  const css::computed::MaximumSize &BlockLayoutFlowMaxHeight(const Box &box) noexcept
  {
    return BlockLayoutIsOrthogonal(box) ? box.Style().LogicalMaxWidth() : box.Style().LogicalMaxHeight();
  }

  const css::computed::MarginEdge &BlockLayoutMargin(const Box &box, LogicalBoxSide side) noexcept
  {
    const auto &style = box.Style();
    switch (BlockLayoutPhysicalSide(BlockLayoutFlowWritingMode(box), side))
    {
      case BoxSide::Top:    return style.MarginTop();
      case BoxSide::Right:  return style.MarginRight();
      case BoxSide::Bottom: return style.MarginBottom();
      case BoxSide::Left:   break;
    }
    return style.MarginLeft();
  }

  const css::computed::InsetEdge &BlockLayoutLogicalInset(const Box &box, const css::ComputedStyle &style,
                                                          LogicalBoxSide side) noexcept
  {
    switch (BlockLayoutPhysicalSide(BlockLayoutFlowWritingMode(box), side))
    {
      case BoxSide::Top:    return style.Top();
      case BoxSide::Right:  return style.Right();
      case BoxSide::Bottom: return style.Bottom();
      case BoxSide::Left:   break;
    }
    return style.Left();
  }

  css::computed::Overflow BlockLayoutInlineOverflow(const css::ComputedStyle &style) noexcept
  {
    return style.GetWritingMode().IsHorizontal() ? style.OverflowX() : style.OverflowY();
  }

  css::computed::Overflow BlockLayoutBlockOverflow(const css::ComputedStyle &style) noexcept
  {
    return style.GetWritingMode().IsHorizontal() ? style.OverflowY() : style.OverflowX();
  }
}
