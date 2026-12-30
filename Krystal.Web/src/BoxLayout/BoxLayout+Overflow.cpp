#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarsQueries.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"

#include <algorithm>

namespace krys::web::layout
{
  BlockLayoutScrollbarAxes BoxLayout::AutoScrollbars(const Box &box) const noexcept
  {
    auto it = _autoScrollbars.find(&box);
    return it == _autoScrollbars.end() ? BlockLayoutScrollbarAxes {} : it->second;
  }

  BlockLayoutEdges BoxLayout::ScrollbarSpace(const ElementBox &box) const noexcept
  {
    const auto &style = box.Style();
    if (ListBoxOf(_tree.GeneratingElement(box)))
    {
      // Always there, at the end of its rows.
      auto space = BlockLayoutEdges {};
      (css::computed::ShouldPlaceVerticalScrollbarOnLeft(style) ? space.Left : space.Right) =
        BlockLayoutScrollbarThickness(style);
      return space;
    }
    if (!box.IsScrollContainer())
    {
      return {};
    }
    auto thickness = BlockLayoutScrollbarThickness(style);
    auto autoShown = AutoScrollbars(box);
    auto horizontalWritingMode = style.GetWritingMode().IsHorizontal();
    auto gutter = !style.ScrollbarGutter().IsAuto();
    auto vertical = style.OverflowY() == css::computed::Overflow::Scroll || autoShown.Vertical
                        || (gutter && horizontalWritingMode)
                      ? thickness
                      : 0_lu;
    auto horizontal = style.OverflowX() == css::computed::Overflow::Scroll || autoShown.Horizontal
                          || (gutter && !horizontalWritingMode)
                        ? thickness
                        : 0_lu;
    auto space = BlockLayoutEdges {};
    space.Bottom = horizontal;
    if (style.ScrollbarGutter().IsStableBothEdges())
    {
      space.Left = space.Right = vertical;
      space.Top = horizontal;
    }
    else if (css::computed::ShouldPlaceVerticalScrollbarOnLeft(style))
    {
      space.Left = vertical;
    }
    else
    {
      space.Right = vertical;
    }
    return BlockLayoutLogicalEdges(space, style.GetWritingMode());
  }

  LayoutRect BoxLayout::OverflowForPropagation(const BoxFragment &fragment) noexcept
  {
    auto rect = LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size());
    const auto &box = *fragment.GeneratingBox;
    if (box.IsLayoutContainmentBox())
    {
      return rect;
    }
    // Its own overflow is in its own writing mode's coordinates, and its border box in its parent's.
    auto writingMode = box.Style().GetWritingMode();
    auto flowWritingMode = BlockLayoutParentWritingMode(box);
    auto ownSize =
      writingMode.IsVertical() == flowWritingMode.IsVertical() ? rect.Size() : rect.Size().TransposedSize();
    auto inFlow = [&](const LayoutRect &ownRect)
    {
      return BlockLayoutRectInFlow(ownRect, writingMode, flowWritingMode, ownSize);
    };
    if (!box.ClipsOverflow())
    {
      rect.Unite(inFlow(fragment.ScrollableOverflow));
      return rect;
    }
    const auto &style = box.Style();
    auto clipped = fragment.ScrollableOverflow;
    auto inlineOverflow = BlockLayoutInlineOverflow(style);
    auto blockOverflow = BlockLayoutBlockOverflow(style);
    if (inlineOverflow == css::computed::Overflow::Clip && blockOverflow == css::computed::Overflow::Visible)
    {
      clipped.SetX(0_lu);
      clipped.SetWidth(ownSize.Width());
      rect.Unite(inFlow(clipped));
    }
    else if (blockOverflow == css::computed::Overflow::Clip
             && inlineOverflow == css::computed::Overflow::Visible)
    {
      clipped.SetY(0_lu);
      clipped.SetHeight(ownSize.Height());
      rect.Unite(inFlow(clipped));
    }
    return rect;
  }

  LayoutRect BoxLayout::ClientBoxRect(const ElementBox &box, const BoxFragment &fragment,
                                      const BlockLayoutBoxEdges &edges) noexcept
  {
    return ClientBoxRect(box, fragment.BorderBoxRect.Size(), edges);
  }

  LayoutRect BoxLayout::ClientBoxRect(const ElementBox &box, LayoutSize size,
                                      const BlockLayoutBoxEdges &edges) noexcept
  {
    auto writingMode = box.Style().GetWritingMode();
    auto physicalEdges = [&](const BlockLayoutEdges &logical)
    {
      return BlockLayoutPhysicalEdges({logical.Top, logical.Right, logical.Bottom, logical.Left},
                                      writingMode);
    };
    auto border = physicalEdges(edges.Border);
    auto scrollbar = physicalEdges(edges.Scrollbar);
    auto vertical = std::max(scrollbar.Left(), scrollbar.Right());
    auto onLeft = !box.Style().ScrollbarGutter().IsStableBothEdges() && scrollbar.Left() > 0;
    if (writingMode.IsVertical())
    {
      size = size.TransposedSize();
    }
    auto client =
      LayoutRect(border.Left() + (onLeft ? vertical : 0_lu), border.Top(),
                 std::max(0_lu, size.Width() - border.Left() - border.Right() - vertical),
                 std::max(0_lu, size.Height() - border.Top() - border.Bottom() - scrollbar.Bottom()));
    return BlockLayoutLogicalRect(client, writingMode, size);
  }

  LayoutRect BoxLayout::ScrollableOverflowRect(const ElementBox &box, const BoxFragment &fragment,
                                               const BlockLayoutBoxEdges &edges,
                                               LayoutUnit clientBottom) const noexcept
  {
    return ScrollableOverflowRect(box, fragment, fragment.BorderBoxRect.Size(), edges, clientBottom);
  }

  LayoutRect BoxLayout::ScrollableOverflowRect(const ElementBox &box, const BoxFragment &fragment,
                                               LayoutSize size, const BlockLayoutBoxEdges &edges,
                                               LayoutUnit clientBottom) const noexcept
  {
    const auto &style = box.Style();
    auto client = ClientBoxRect(box, size, edges);
    auto overflow = client;
    auto limited = box.IsScrollContainer() || Is<InitialContainingBlock>(box);
    // A flex or grid container's reaches past its start edges as far as its content alignment pushes it,
    // as the render tree has it.
    auto startOverflow = LayoutSize {};
    if (auto found = _alignmentStartOverflows.find(&box); found != _alignmentStartOverflows.end())
    {
      startOverflow = found->second;
    }
    auto isColumn = box.IsFlexBox() && css::computed::IsColumnDirection(style.FlexDirection());
    auto topAllowance = isColumn ? startOverflow.Width() : startOverflow.Height();
    auto inlineAllowance = isColumn ? startOverflow.Height() : startOverflow.Width();
    // The viewport's writing mode is the root element's.
    const auto *root = Is<InitialContainingBlock>(box) ? box.FirstChild() : nullptr;
    auto writingMode =
      root && root->IsDocumentBox() ? root->Style().GetWritingMode() : style.GetWritingMode();
    auto add = [&](LayoutRect rect)
    {
      if (rect.IsEmpty() || client.Contains(rect))
      {
        return;
      }
      if (limited)
      {
        // Past the block start and the inline start (the line-left, left to right), scrolling can't
        // reach.
        rect.ShiftYEdgeTo(std::max(rect.Y(), client.Y() - topAllowance));
        if (writingMode.IsBidiLTR())
        {
          rect.ShiftXEdgeTo(std::max(rect.X(), client.X() - inlineAllowance));
        }
        else
        {
          rect.ShiftMaxXEdgeTo(std::min(rect.MaxX(), client.MaxX() + inlineAllowance));
        }
        if (rect.IsEmpty() || client.Contains(rect))
        {
          return;
        }
      }
      overflow.Unite(rect);
    };

    // A left-to-right grid's tracks, with its end padding after them, as the render tree has it.
    if (auto extents = _gridTrackExtents.find(&box);
        extents != _gridTrackExtents.end() && limited && writingMode.IsBidiLTR())
    {
      add(LayoutRect(
        LayoutPoint {},
        LayoutSize(fragment.ContentBoxRect.X() + extents->second.Width() + edges.Padding.Right,
                   fragment.ContentBoxRect.Y() + extents->second.Height() + edges.Padding.Bottom)));
    }

    // A multi-column container's columns, as far as each set's last.
    for (const auto &set : fragment.RareData().ColumnSets)
    {
      auto step = (fragment.RareData().ColumnWidth + fragment.RareData().ColumnGap)
                  * static_cast<int32>(set.ColumnCount - 1);
      auto left = style.GetWritingMode().IsLogicalLeftInlineStart()
                    ? step
                    : fragment.ContentBoxRect.Width() - fragment.RareData().ColumnWidth - step;
      add(LayoutRect(fragment.ContentBoxRect.X() + left, set.Top, fragment.RareData().ColumnWidth,
                     set.ColumnHeight));
    }
    // In-flow children, and atomic inline-level boxes on its lines.
    auto containsFloats = IsBlockFormattingContextRoot(box);
    for (const auto &child : fragment.Children)
    {
      const auto &childBox = *child.GeneratingBox;
      if (childBox.IsOutOfFlowPositioned() || (childBox.IsFloatingPositioned() && !containsFloats))
      {
        continue;
      }
      auto rect = OverflowForPropagation(child);
      rect.MoveBy(child.BorderBoxRect.Location());
      add(rect);
    }
    // The floats in the blocks in it that don't contain their own.
    if (containsFloats)
    {
      AddFloatsOverflow(fragment, LayoutPoint {}, add, true);
    }
    for (const auto &line : fragment.Lines)
    {
      add(line.ScrollableOverflow);
    }
    AddOutOfFlowOverflow(box, fragment, LayoutPoint {}, add);
    if (box.ClipsOverflow())
    {
      add(LayoutRect(client.X(), client.Y(), 1_lu, std::max(0_lu, clientBottom - client.Y())));
    }
    return overflow;
  }

  LayoutRect BoxLayout::TablePartOverflow(const BoxFragment &fragment) noexcept
  {
    auto overflow = LayoutRect(LayoutPoint {}, fragment.BorderBoxRect.Size());
    auto add = [&](const LayoutRect &rect)
    {
      overflow.Unite(rect);
    };
    for (const auto &child : fragment.Children)
    {
      if (!child.GeneratingBox->IsOutOfFlowPositioned())
      {
        auto rect = OverflowForPropagation(child);
        rect.MoveBy(child.BorderBoxRect.Location());
        add(rect);
      }
    }
    AddOutOfFlowOverflow(Downcast<ElementBox>(*fragment.GeneratingBox), fragment, LayoutPoint {}, add);
    return overflow;
  }

  LayoutRect BoxLayout::BrokenBoxOverflow(const BoxFragment &fragment) const noexcept
  {
    const auto &box = Downcast<ElementBox>(*fragment.GeneratingBox);
    if (box.IsTableBox() || (box.IsInternalTableBox() && !box.IsTableCell()))
    {
      return TablePartOverflow(fragment);
    }
    auto edges = ResolveBlockLayoutBoxEdges(box, 0_lu);
    if (!fragment.IsFirstForBox)
    {
      edges.Border.Top = 0_lu;
    }
    if (!fragment.IsLastForBox)
    {
      edges.Border.Bottom = 0_lu;
    }
    return ScrollableOverflowRect(box, fragment, edges,
                                  fragment.BorderBoxRect.Height() - edges.Border.Bottom);
  }

  template <typename TAdd>
  void BoxLayout::AddFloatsOverflow(const BoxFragment &parent, LayoutPoint offset, TAdd &add,
                                    bool top) noexcept
  {
    for (const auto &child : parent.Children)
    {
      const auto *childBox = DynamicDowncast<ElementBox>(*child.GeneratingBox);
      if (!childBox || childBox->IsOutOfFlowPositioned())
      {
        continue;
      }
      auto childOffset = offset;
      childOffset.MoveBy(child.BorderBoxRect.Location());
      if (childBox->IsFloatingPositioned())
      {
        if (!top)
        {
          auto rect = OverflowForPropagation(child);
          rect.MoveBy(childOffset);
          add(rect);
        }
        continue;
      }
      if (childBox->IsBlockLevelBox() && !IsBlockFormattingContextRoot(*childBox))
      {
        AddFloatsOverflow(child, childOffset, add, false);
      }
    }
  }

  template <typename TAdd>
  void BoxLayout::AddOutOfFlowOverflow(const ElementBox &containingBlock, const BoxFragment &parent,
                                       LayoutPoint offset, TAdd &add) noexcept
  {
    for (const auto &child : parent.Children)
    {
      const auto &childBox = *child.GeneratingBox;
      if (!childBox.IsOutOfFlowPositioned() && childBox.IsKnownToHoldWhatsPositionedInIt())
      {
        continue;
      }
      auto childOffset = offset;
      childOffset.MoveBy(child.BorderBoxRect.Location());
      // Fixed boxes in the initial containing block don't scroll with the content.
      if (childBox.IsOutOfFlowPositioned() && &childBox.OutOfFlowContainingBlock() == &containingBlock
          && !(childBox.IsFixedPositioned() && Is<InitialContainingBlock>(containingBlock)))
      {
        auto rect = OverflowForPropagation(child);
        rect.MoveBy(childOffset);
        add(rect);
      }
      AddOutOfFlowOverflow(containingBlock, child, childOffset, add);
    }
  }

  BlockLayoutScrollbarAxes BoxLayout::ContentOverflows(const ElementBox &box, const BoxFragment &fragment,
                                                       const BlockLayoutBoxEdges &edges) noexcept
  {
    auto client = ClientBoxRect(box, fragment, edges);
    const auto &overflow = fragment.ScrollableOverflow;
    const auto &size = fragment.BorderBoxRect.Size();
    auto alongBlockAxis = RoundToInt(overflow.Height()) > RoundToInt(client.Height())
                          && size.Width() > edges.Border.Left + edges.Border.Right;
    auto alongInlineAxis = RoundToInt(overflow.Width()) > RoundToInt(client.Width())
                           && size.Height() > edges.Border.Top + edges.Border.Bottom;
    if (box.Style().GetWritingMode().IsVertical())
    {
      return {alongInlineAxis, alongBlockAxis};
    }
    return {alongBlockAxis, alongInlineAxis};
  }
}
