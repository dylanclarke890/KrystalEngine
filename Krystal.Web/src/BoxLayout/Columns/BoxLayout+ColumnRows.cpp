#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  template <typename TPlace>
  auto BoxLayout::PlaceAsHighAsItWas(const ColumnRowItem &item, const TPlace &place) noexcept
  {
    auto height = item.Fragment->BorderBoxRect.Height();
    if (item.HasFixedHeight || (item.IsStretched && IsUnbreakableItem(*item.Box))
        || (!item.HasIndefiniteHeight && !item.IsStretched && HoldsHeightsOfContainingBlock(*item.Box)))
    {
      return place(Maybe<LayoutUnit>(height));
    }
    auto placed = place(Maybe<LayoutUnit> {});
    // What boxes around it clone at the ends of columns isn't in its height.
    const auto &placedRect = placed.LaidOut.Fragment.BorderBoxRect;
    auto placedTop = FlowTopOf(item.Box->Parent()) + placedRect.Y();
    auto placedHeight = _columns->Flow.HeightBetween(placedTop, placedTop + placedRect.Height());
    if (placedHeight == height || _columns->Flow.IsRestarting() || ClonesDecorations(*item.Box))
    {
      return placed;
    }
    auto contentHeight = LayOutRowItem(item, 0_lu, null).Fragment.BorderBoxRect.Height();
    auto holdsContent = contentHeight <= height;
    if (holdsContent && item.IsStretched)
    {
      return place(Maybe<LayoutUnit> {});
    }
    return place(
      Maybe<LayoutUnit>(height + (holdsContent ? std::max(placedHeight - contentHeight, 0_lu) : 0_lu)));
  }

  LaidOutBlockBox BoxLayout::LayOutRowItem(const ColumnRowItem &item, LayoutUnit top,
                                           Maybe<LayoutUnit> height) noexcept
  {
    if (item.HasIndefiniteHeight)
    {
      _indefiniteFlexedHeights.insert(item.Box);
    }
    auto measuresAuto = item.HasContentHeight && !height && _autoHeightBoxes.insert(item.Box).second;
    auto edges = item.CellEdges ? *item.CellEdges : ItemBoxEdges(*item.Box, item.ContainingBlockWidth);
    if (item.ContentOffset)
    {
      edges.Border.Top += *item.ContentOffset;
    }
    auto unusedFloats = CreateBlockLayoutFloats(BlockFormattingContextRootOf(*item.Box));
    auto laidOut = LayoutBlockBox(
      *item.Box,
      {.ContainingBlockWidth = item.ContainingBlockWidth,
       .ContainingBlockHeight = item.ContainingBlockHeight,
       .Top = top,
       .ContentWidth = item.Fragment->BorderBoxRect.Width() - edges.HorizontalBorderAndPadding(),
       .ContentHeight = height ? Maybe<LayoutUnit>(*height - edges.VerticalBorderAndPadding()) : null,
       .Borders = item.CellEdges ? Maybe<BlockLayoutEdges>(edges.Border) : null},
      unusedFloats);
    _indefiniteFlexedHeights.erase(item.Box);
    if (measuresAuto)
    {
      _autoHeightBoxes.erase(item.Box);
    }
    return laidOut;
  }

  bool BoxLayout::IsUnbreakableItem(const ElementBox &item) const noexcept
  {
    return AvoidsBreaksInside(item) || IsMonolithic(item, _tree.GeneratingElement(item));
  }

  void BoxLayout::SetPlacedRowItem(BlockLayoutColumns &columns, const ColumnRowItem &item,
                                   LaidOutBlockBox laidOut) noexcept
  {
    auto rect = laidOut.Fragment.BorderBoxRect;
    auto relativeOffset =
      RelativePositionOffset(*item.Box, item.ContainingBlockWidth, item.ContainingBlockHeight);
    auto left = item.Fragment->BorderBoxRect.X();
    columns.Placements.Blocks[item.Box].RelativeOffset = relativeOffset;
    _layoutState->EnsureGeometryForBox(*item.Box).SetTopLeft({left - relativeOffset.Width(), rect.Y()});
    *item.Top = rect.Y();
    *item.FirstBaseline = laidOut.FirstBaseline;
    *item.LastBaseline = laidOut.LastBaseline;
    *item.Fragment = krys::move(laidOut.Fragment);
    rect.SetLocation({left, rect.Y() + relativeOffset.Height()});
    item.Fragment->BorderBoxRect = rect;
  }

  LayoutUnit BoxLayout::EndOfRowGap(ColumnFlow &columnFlow, LayoutUnit end, LayoutUnit gap,
                                    bool isFirst) noexcept
  {
    if (gap <= 0)
    {
      return end + gap;
    }
    if (!isFirst)
    {
      return columnFlow.EndOfMargin(end, end + gap);
    }
    return columnFlow.Fill(end, end + gap, true);
  }

  LayoutUnit BoxLayout::PlaceColumnItemsInColumns(BlockLayoutColumns &columns, const ElementBox &container,
                                                  LayoutUnit contentTop, List<ColumnRowItem> &items,
                                                  BreakAppeal firstAppeal) noexcept
  {
    auto &columnFlow = columns.Flow;
    auto containerTop = FlowTopOf(container);
    auto end = columnFlow.Continue(containerTop + contentTop);
    auto unbrokenEnd = contentTop;
    auto breakAfter = ColumnBreak::Auto;
    auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
    {
      _lineClamp = lineClamp;
      _textBoxTrim = textBoxTrim;
    };
    for (auto &item : items)
    {
      auto isFirst = &item == &items.front();
      auto breakBefore = std::max(breakAfter, BreakBefore(*item.Box));
      auto gap = *item.Top - unbrokenEnd;
      unbrokenEnd = *item.Top + item.Fragment->BorderBoxRect.Height();
      auto forcedTop =
        !isFirst && breakBefore == ColumnBreak::Force ? columnFlow.ForceBreak(end) : Maybe<LayoutUnit> {};
      // Its margin above takes up the flow, across breaks too, unlike what else is between the items.
      auto marginAbove = std::max(ItemBoxEdges(*item.Box, item.ContainingBlockWidth).Margin.Top, 0_lu);
      auto top = forcedTop ? *forcedTop : EndOfRowGap(columnFlow, end, gap - marginAbove, isFirst);
      if (marginAbove > 0)
      {
        top = columnFlow.Fill(top, top + marginAbove, true);
      }
      auto appeal = isFirst && gap <= 0                 ? firstAppeal
                    : breakBefore == ColumnBreak::Avoid ? BreakAppeal::Avoided
                                                        : BreakAppeal::Allowed;
      auto position = columnFlow.CurrentPosition();
      auto breaks = columnFlow.Breaks();
      auto isPlaced = false;
      auto placed = PlaceAsHighAsItWas(item,
                                       [&](Maybe<LayoutUnit> height)
                                       {
                                         if (std::exchange(isPlaced, true))
                                         {
                                           undo();
                                           columnFlow.GoBackTo(position);
                                           columnFlow.RestoreBreaks(breaks);
                                         }
                                         auto result = PlacedColumnRowItem {};
                                         columns.ParallelBoxes.push_back(item.Box);
                                         result.LaidOut = LayoutInColumns(
                                           columnFlow, *item.Box, item.ContainingBlockWidth, containerTop,
                                           top - containerTop, appeal, [&](LayoutUnit laidOutTop)
                                           { return LayOutRowItem(item, laidOutTop, height); }, undo);
                                         columns.ParallelBoxes.pop_back();
                                         return result;
                                       });
      undo();
      if (columnFlow.IsRestarting())
      {
        break;
      }
      end = columnFlow.Continue(containerTop + placed.LaidOut.Fragment.BorderBoxRect.MaxY());
      breakAfter = BreakAfter(*item.Box);
      SetPlacedRowItem(columns, item, krys::move(placed.LaidOut));
    }
    _breaksAfterRows.insert_or_assign(&container, breakAfter);
    return end - containerTop;
  }

  LayoutUnit BoxLayout::PlaceRowsInColumns(BlockLayoutColumns &columns, const ElementBox &container,
                                           LayoutUnit contentTop, List<ColumnRow> &rows,
                                           bool hasContentBefore) noexcept
  {
    auto &columnFlow = columns.Flow;
    auto containerTop = FlowTopOf(container);
    auto end = columnFlow.Continue(containerTop + contentTop) - containerTop;
    auto unbrokenEnd = contentTop;
    auto breakAfter = ColumnBreak::Auto;
    auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
    {
      _lineClamp = lineClamp;
      _textBoxTrim = textBoxTrim;
    };
    auto itemAppeal = BreakAppeal::Allowed;
    auto endOfRowsFirstColumn = LayoutUnit::Max();
    // Moving a flex item that no column has room for doesn't keep it whole, so one that's aligned into a
    // later column than its row starts in breaks where it is.
    auto breaksWhereItIs = [&](const ColumnRowItem &item, LayoutUnit itemTop)
    {
      if (!container.IsFlexBox() || itemTop < endOfRowsFirstColumn || !AvoidsBreaksInside(*item.Box)
          || IsMonolithic(*item.Box, _tree.GeneratingElement(*item.Box)))
      {
        return false;
      }
      auto nextColumnTop = columnFlow.NextColumnTopAt(itemTop);
      return item.Fragment->BorderBoxRect.Height() > columnFlow.EndOfColumnAt(nextColumnTop) - nextColumnTop;
    };
    auto placeAt = [&](const ColumnRowItem &item, LayoutUnit top, Maybe<LayoutUnit> height)
    {
      undo();
      auto marginAbove = std::max(item.Margin.Top, 0_lu);
      auto placed = PlacedColumnRowItem {};
      columns.ParallelBoxes.push_back(item.Box);
      auto start = columnFlow.BeginFloat(containerTop + top - marginAbove);
      placed.LaidOut = LayoutInColumns(
        columnFlow, *item.Box, item.ContainingBlockWidth, containerTop, top,
        breaksWhereItIs(item, containerTop + top) ? BreakAppeal::LastResort : itemAppeal,
        [&](LayoutUnit laidOutTop) { return LayOutRowItem(item, laidOutTop, height); }, undo);
      auto borderBottom = containerTop + placed.LaidOut.Fragment.BorderBoxRect.MaxY();
      auto bottom = columnFlow.Continue(borderBottom);
      // What it says it holds beyond its columns isn't in its own height.
      placed.Overflow = std::max(borderBottom - bottom, columns.Placements.Blocks[item.Box].Overflow);
      // A grid item's margins are part of its row; the ends of columns cut a flex item's below it off.
      placed.End =
        (container.IsGridFormattingContext() ? columnFlow.Continue(bottom + item.Margin.Bottom)
                                             : columnFlow.EndOfMargin(bottom, bottom + item.Margin.Bottom))
        - containerTop;
      placed.MarginCut = bottom + item.Margin.Bottom - containerTop - placed.End;
      placed.Extent = columnFlow.EndFloat(krys::move(start));
      columns.ParallelBoxes.pop_back();
      undo();
      return placed;
    };
    // How far down the items that span several rows have the last of them end.
    List<LayoutUnit> rowEnds;
    rowEnds.resize(rows.size(), LayoutUnit::Min());
    auto overflowOfRows = 0_lu;
    for (size_t index = 0; index < rows.size(); ++index)
    {
      auto &row = rows[index];
      auto breakBefore = std::max(breakAfter, row.BreakBefore);
      breakAfter = row.BreakAfter;
      for (auto &item : row.Items)
      {
        breakBefore = std::max(breakBefore, BreakBefore(*item.Box));
        breakAfter = std::max(breakAfter, BreakAfter(*item.Box));
        if (row.HasFixedHeight && std::exchange(item.IsStretched, false))
        {
          item.HasFixedHeight = true;
        }
      }
      if (!index)
      {
        SetBreakBeforeRows(columns, container, breakBefore);
      }
      auto gap = row.Top - unbrokenEnd;
      unbrokenEnd = row.Top + row.Height;
      auto forcedTop = (index || hasContentBefore) && breakBefore == ColumnBreak::Force
                         ? columnFlow.ForceBreak(containerTop + end)
                         : Maybe<LayoutUnit> {};
      auto appeal = !index && gap <= 0 && !hasContentBefore ? BreakAppeal::LastResort
                    : breakBefore == ColumnBreak::Avoid     ? BreakAppeal::Avoided
                                                            : BreakAppeal::Allowed;
      // The first row of a container that ends in this column stays there with it.
      // With no better place to break before a row that avoids a break there, its items break instead.
      itemAppeal = appeal == BreakAppeal::Avoided && !columnFlow.HasBreakBetterThanAvoided()
                     ? BreakAppeal::Avoided
                   : appeal == BreakAppeal::LastResort && columnFlow.IsConfined() ? BreakAppeal::LastResort
                                                                                  : BreakAppeal::Allowed;
      List<PlacedColumnRowItem> placedItems;
      auto top = PlaceRowTogether(
        columnFlow, forcedTop ? *forcedTop : EndOfRowGap(columnFlow, containerTop + end, gap, !index), appeal,
        [&](LayoutUnit placedTop) -> Maybe<ColumnFlow::FloatExtent>
        {
          placedItems.clear();
          endOfRowsFirstColumn = columnFlow.EndOfColumnAt(placedTop);
          auto shortOfRoom = Maybe<ColumnFlow::FloatExtent> {};
          for (const auto &item : row.Items)
          {
            auto offset = *item.Top - row.Top;
            auto isAtColumnTop = columnFlow.IsAtColumnTop(placedTop);
            // One that overflows its row upwards doesn't start in the column before.
            auto itemTop = placedTop - containerTop
                           + (columnFlow.StartsColumn(placedTop) ? std::max(offset, 0_lu) : offset);
            if (item.ContentOffset)
            {
              // A cell that breaks has its content at its top, however it's aligned, as in Chrome.
              auto itemBottom = containerTop + itemTop + item.Fragment->BorderBoxRect.Height();
              *item.ContentOffset =
                itemBottom > columnFlow.EndOfColumnAt(placedTop) ? 0_lu : item.AlignedContentOffset;
            }
            auto placed = PlaceAsHighAsItWas(item, [&](Maybe<LayoutUnit> height)
                                             { return placeAt(item, itemTop, height); });
            auto isMoved = placed.LaidOut.Fragment.BorderBoxRect.Y() != itemTop;
            if (isMoved && offset <= std::max(item.Margin.Top, 0_lu) && !isAtColumnTop)
            {
              return placed.Extent;
            }
            // Nothing would be left of the row if none stayed. A flex item that only its margin has go
            // to a later column leaves that behind.
            auto endOfColumn = columnFlow.EndOfColumnAt(placedTop);
            auto isInLaterColumn = containerTop + placed.LaidOut.Fragment.BorderBoxRect.Y() >= endOfColumn
                                   && (!container.IsFlexBox() || containerTop + itemTop < endOfColumn);
            shortOfRoom =
              isInLaterColumn && (placedItems.empty() || shortOfRoom) ? Maybe(placed.Extent) : null;
            placedItems.push_back(krys::move(placed));
          }
          return shortOfRoom;
        });
      if (columnFlow.IsRestarting())
      {
        break;
      }

      // Content that overflows its column doesn't make the row higher, unless the row ends before that.
      auto rowTop = top - containerTop;
      auto overflow = 0_lu;
      for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
      {
        const auto &item = row.Items[itemIndex];
        const auto &placed = placedItems[itemIndex];
        rowEnds[item.LastRow] = std::max(rowEnds[item.LastRow], placed.End);
        auto endOfColumn = columnFlow.EndOfColumnAt(containerTop + placed.LaidOut.Fragment.BorderBoxRect.Y());
        overflow = std::max(overflow, std::min(placed.Overflow, top + row.Height - endOfColumn));
      }
      auto rowEnd = columnFlow.EndOfHeight(containerTop + rowTop, row.Height - overflow) - containerTop;
      if (!row.HasFixedHeight)
      {
        // Where a column cuts off the margins of all the items that reach the row's end, it ends there.
        auto cut = Maybe<LayoutUnit> {};
        for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
        {
          const auto &placed = placedItems[itemIndex];
          if (row.Items[itemIndex].LastRow == index && placed.End + placed.MarginCut >= rowEnd)
          {
            cut = std::min(cut.value_or(placed.MarginCut), placed.MarginCut);
          }
        }
        rowEnd = std::max(rowEnd - cut.value_or(0_lu), rowEnds[index]);
      }
      for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
      {
        const auto &item = row.Items[itemIndex];
        auto &placed = placedItems[itemIndex];
        auto itemEnd = item.LastRow == index
                         ? rowEnd
                         : rowTop + rows[item.LastRow].Top + rows[item.LastRow].Height - row.Top;
        // Percentages in it are of the height it comes to have.
        if (item.IsStretched && !placed.Overflow
            && (placed.End < itemEnd
                || (placed.End == itemEnd && !item.CellEdges && HoldsHeightsOfContainingBlock(*item.Box))))
        {
          const auto &rect = placed.LaidOut.Fragment.BorderBoxRect;
          auto itemTop = containerTop + rect.Y();
          placed = placeAt(item, rect.Y(),
                           columnFlow.HeightBetween(itemTop, itemTop + rect.Height() + itemEnd - placed.End));
        }
      }
      for (size_t itemIndex = 0; itemIndex < row.Items.size(); ++itemIndex)
      {
        const auto &item = row.Items[itemIndex];
        auto &placed = placedItems[itemIndex];
        columnFlow.TakeFloat(placed.Extent);
        SetPlacedRowItem(columns, item, krys::move(placed.LaidOut));
      }
      if (columnFlow.IsRestarting())
      {
        break;
      }
      auto rowHeight = columnFlow.HeightBetween(containerTop + rowTop, containerTop + rowEnd);
      end = columnFlow.Fill(containerTop + rowTop, containerTop + rowTop + rowHeight, true) - containerTop;
      if (columnFlow.IsRestarting())
      {
        break;
      }
      if (overflow > 0)
      {
        columnFlow.TakeOverflow(columnFlow.EndOfColumnAt(containerTop + rowTop), overflow);
        overflowOfRows += overflow;
      }
      row.Top = rowTop;
      row.Height = end - rowTop;
    }
    columns.Placements.Blocks[&container].Overflow = overflowOfRows;
    _breaksAfterRows.insert_or_assign(&container, breakAfter);
    return end;
  }
}
