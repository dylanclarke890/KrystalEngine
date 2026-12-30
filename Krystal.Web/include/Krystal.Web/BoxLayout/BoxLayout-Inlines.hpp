#pragma once

#include "Krystal.Core/Utils/ScopeExit.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"

#include <algorithm>
#include <utility>

namespace krys::web::layout
{
  template <typename TSize>
  Maybe<LayoutUnit> BoxLayout::ContentHeightFromStyle(const ElementBox &box, const TSize &size,
                                                      Maybe<LayoutUnit> containingBlockHeight,
                                                      const BlockLayoutBoxEdges &edges) const noexcept
  {
    auto scrollbars = edges.Scrollbar.Top + edges.Scrollbar.Bottom;
    if (size.IsFillAvailable())
    {
      auto stretched = StretchedHeight(box, containingBlockHeight, edges.Margin);
      return stretched
               ? Maybe<LayoutUnit>(std::max(-scrollbars, *stretched - edges.VerticalBorderAndPadding()))
               : null;
    }
    return BlockLayoutSizeLessScrollbars(size, containingBlockHeight, edges.VerticalBorderAndPadding(),
                                         scrollbars, box.Style());
  }

  auto BoxLayout::WithKnownHeights(const ElementBox &box, const BlockLayoutKnownHeights &heights,
                                   const auto &measure) noexcept
  {
    auto previous = std::exchange(_knownHeights[&box], heights);
    auto restore = MakeScopeExit([&] { _knownHeights.insert_or_assign(&box, previous); });
    return measure();
  }

  template <typename TLayOut, typename TUndo>
  LaidOutBlockBox BoxLayout::LayoutInColumns(ColumnFlow &columnFlow, const ElementBox &child,
                                             LayoutUnit width, LayoutUnit columnFlowTop, LayoutUnit top,
                                             BreakAppeal appeal, const TLayOut &layOut, const TUndo &undo,
                                             LayoutUnit marginAbove,
                                             const List<ColumnFlow::Skip> &skips) noexcept
  {
    if (IsMonolithic(child, _tree.GeneratingElement(child)))
    {
      for (;;)
      {
        auto laidOut = layOut(top);
        auto placed = columnFlow.TryPlace(columnFlowTop + top - marginAbove,
                                          marginAbove + laidOut.Fragment.BorderBoxRect.Height(), appeal)
                      + marginAbove - columnFlowTop;
        if (placed == top)
        {
          auto column = columnFlow.CurrentColumn();
          PlaceBlockInColumns(child, columnFlowTop + top, laidOut, column, column, false);
          return laidOut;
        }
        undo();
        top = placed;
      }
    }

    // Its top border and padding come first, with a fieldset's legend.
    auto edges = ResolveBlockLayoutBoxEdges(child, width);
    // A table's may come after a caption, so it sees to them itself.
    auto spaceAbove = IsBlockLayoutTable(child) ? 0_lu : edges.Border.Top + edges.Padding.Top;
    auto avoidsBreaks = AvoidsBreaksInside(child);
    if (child.IsTableCell())
    {
      // FIXME: A row group that avoids breaks only keeps each of its rows together.
      avoidsBreaks =
        avoidsBreaks || AvoidsBreaksInside(child.Parent()) || AvoidsBreaksInside(child.Parent().Parent());
    }
    auto position = columnFlow.CurrentPosition();
    for (;;)
    {
      top = (child.IsOutOfFlowPositioned()
               ? columnFlow.Stay(columnFlowTop + top, spaceAbove)
               : columnFlow.Place(columnFlowTop + top - marginAbove, marginAbove + spaceAbove, appeal)
                   + marginAbove)
            - columnFlowTop;
      auto contentPosition = columnFlow.CurrentPosition();
      auto firstColumn = columnFlow.CurrentColumn();
      if (avoidsBreaks)
      {
        columnFlow.BeginAvoidingBreaks();
      }
      // What's in a box that's as high as it says, and has room for that, doesn't take it along when it
      // hasn't itself.
      auto height = child.IsTableCell() || IsBlockLayoutTable(child)
                      ? null
                      : ContentHeightFromStyle(child, child.Style().LogicalHeight(), null, edges);
      auto isConfined = height && !columnFlow.StartsColumn(columnFlowTop + top)
                        && columnFlowTop + top + *height + edges.VerticalBorderAndPadding()
                             <= columnFlow.EndOfColumnAt(columnFlowTop + top);
      auto outerConfinement = columnFlow.BeginConfinement(isConfined);
      auto cloneCount = columnFlow.CloneCount();
      auto beginClone = [&]
      {
        columnFlow.EndClones(cloneCount);
        if (!skips.empty())
        {
          columnFlow.BeginSkipping(skips);
        }
        // A table's start below its captions, so it sees to them itself.
        if (ClonesDecorations(child) && !IsBlockLayoutTable(child))
        {
          columnFlow.BeginClone(edges.Border.Top + edges.Padding.Top,
                                edges.Border.Bottom + edges.Padding.Bottom, columnFlowTop + top + spaceAbove,
                                height, child.Style().BoxSizing() == css::computed::BoxSizing::BorderBox);
        }
      };
      beginClone();
      auto laidOut = layOut(top);
      while (columnFlow.RestartsAfter(contentPosition))
      {
        // The flow breaks somewhere in it.
        columnFlow.GoBackTo(contentPosition);
        undo();
        beginClone();
        laidOut = layOut(top);
      }
      columnFlow.EndConfinement(outerConfinement);
      columnFlow.EndClones(cloneCount);
      if (!columnFlow.IsRestarting() && !PaginatingColumns(child))
      {
        // What it has in columns of its own is in the flow as a whole, broken into rows where it needs to
        // be.
        auto bottom = columnFlowTop + top + laidOut.Fragment.BorderBoxRect.Height();
        (void)columnFlow.Fill(columnFlowTop + top + spaceAbove, bottom, true);
      }
      if (avoidsBreaks)
      {
        columnFlow.EndAvoidingBreaks();
      }
      if (auto space = laidOut.Fragment.ContentBoxRect.Y(); child.IsFieldset() && space != spaceAbove)
      {
        spaceAbove = space;
      }
      else if (!columnFlow.RestartsAfter(position))
      {
        PlaceBlockInColumns(child, columnFlowTop + top, laidOut, firstColumn, columnFlow.CurrentColumn(),
                            !spaceAbove);
        _columns->Placements.Blocks[&child].Skips = skips;
        if (ClonesDecorations(child))
        {
          _columns->Placements.Blocks[&child].ClonedAbove = edges.Border.Top + edges.Padding.Top;
        }
        return laidOut;
      }
      // It goes to the next column, or its legend comes with its top border.
      columnFlow.GoBackTo(position);
      undo();
    }
  }

  template <typename TPlace>
  LayoutUnit BoxLayout::PlaceRowTogether(ColumnFlow &columnFlow, LayoutUnit top, BreakAppeal appeal,
                                         const TPlace &place) noexcept
  {
    for (;;)
    {
      auto position = columnFlow.CurrentPosition();
      top = columnFlow.Place(top, 0_lu, appeal);
      if (columnFlow.IsRestarting())
      {
        return top;
      }
      auto shortOfRoom = place(top);
      if (!shortOfRoom || columnFlow.IsAtColumnTop(top))
      {
        return top;
      }
      columnFlow.GoBackTo(position);
      top = columnFlow.LeaveColumn(top, appeal, *shortOfRoom);
      if (columnFlow.IsRestarting())
      {
        return top;
      }
    }
  }

  template <typename TLayout>
  LaidOutBlockBox BoxLayout::LayoutMulticolBox(const ElementBox &box, LayoutUnit usedWidth,
                                               Maybe<LayoutUnit> definiteHeight, Maybe<LayoutUnit> maxHeight,
                                               const BlockLayoutBoxEdges &edges, const TLayout &layout,
                                               bool &scrollbarsChanged) noexcept
  {
    const auto &style = box.Style();
    // A normal gap is 1em.
    const auto &gap = style.ColumnGap();
    auto columnGap = gap.IsNormal()
                       ? LayoutUnit(style.GetFontDescription().ComputedSize)
                       : css::ToUsedKeywordsAsZero<LayoutUnit>(gap, usedWidth, style.UsedZoomForLength());
    const auto &columnCount = style.ColumnCount();
    const auto &columnWidth = style.ColumnWidth();
    auto columnWidthLength = columnWidth.TryLength();
    auto specifiedWidth = std::max(
      1_lu,
      columnWidthLength ? css::ToUsed<LayoutUnit>(*columnWidthLength, style.UsedZoomForLength()) : 0_lu);
    auto columnCountValue = columnCount.TryValue();
    auto specifiedCount =
      std::max<uint32>(1, columnCountValue ? static_cast<uint32>(columnCountValue->Value) : 1);
    auto count = specifiedCount;
    auto width = usedWidth;
    if (columnWidth.IsAuto())
    {
      width = std::max(0_lu, (usedWidth - ((count - 1) * columnGap)) / count);
    }
    else
    {
      auto fitting = ((usedWidth + columnGap) / (specifiedWidth + columnGap)).ToUnsigned();
      count = columnCount.IsAuto() ? std::max<uint32>(1, fitting)
                                   : std::max<uint32>(std::min(specifiedCount, fitting), 1);
      width = ((usedWidth + columnGap) / count) - columnGap;
    }
    // A column set for the content before its first spanner, if any comes before it, and one after each.
    List<const ElementBox *> spanners;
    CollectColumnSpanners(box, box, spanners);
    if (spanners.empty() || box.FirstChild() != spanners.front())
    {
      spanners.insert(spanners.begin(), nullptr);
    }
    // In the column of another, its columns end where that does, and more go on in the next.
    // @see https://drafts.csswg.org/css-multicol-1/#pagination-and-overflow-outside-multicol
    auto contentTop = edges.Border.Top + edges.Scrollbar.Top + edges.Padding.Top;
    auto *outer = PaginatingColumnsAround(box);
    auto roomBelow = [this, outer, &box, contentTop](LayoutUnit top) -> Maybe<LayoutUnit>
    {
      auto offset = OuterFlowOffset(*outer, box, contentTop + top);
      return outer->Flow.HasColumnHeightAt(offset)
               ? Maybe<LayoutUnit>(outer->Flow.EndOfColumnAt(offset) - offset)
               : null;
    };
    auto columnFlow = ColumnFlow(count, spanners.size(), definiteHeight.value_or(0_lu), maxHeight,
                                 style.ColumnFill() == css::computed::ColumnFill::Balance,
                                 outer ? ColumnFlow::RoomBelow(roomBelow) : ColumnFlow::RoomBelow {});
    auto columns =
      BlockLayoutColumns {&box, contentTop, width, columnGap, krys::move(spanners), krys::move(columnFlow)};
    columns.Outer = outer;
    columns.NeededRoom.resize(columns.Spanners.size());
    // Only the last pass counts for those.
    auto outerPosition = outer ? outer->Flow.CurrentPosition() : ColumnFlow::Position {};
    auto outerBreaks = outer ? outer->Flow.Breaks() : List<ColumnFlow::Break> {};
    auto *previous = std::exchange(_columns, &columns);
    auto laidOut = LaidOutBlockBox {};
    do
    {
      if (outer)
      {
        outer->Flow.GoBackTo(outerPosition);
        outer->Flow.RestoreBreaks(outerBreaks);
      }
      columns.NeedsAnotherPass = false;
      columns.Placements = {};
      columns.Flow.BeginPass();
      auto start = columns.Flow.CurrentPosition();
      laidOut = layout();
      while (columns.Flow.IsRestarting() && !columns.ScrollbarsChanged)
      {
        columns.Flow.GoBackTo(start);
        laidOut = layout();
      }
      ++columns.PassCount;
    } while (columns.NeedsAnotherPass);
    scrollbarsChanged = columns.ScrollbarsChanged;
    _columns = previous;
    if (!previous)
    {
      _linesInColumns.clear();
    }
    return laidOut;
  }

  template <typename TSize>
  Maybe<LayoutUnit> BoxLayout::TableKeywordWidth(const TSize &size, const IntrinsicWidths &content,
                                                 LayoutUnit available) noexcept
  {
    return size.IsFillAvailable() ? Maybe<LayoutUnit>(std::max(0_lu, available))
           : size.IsMinContent()  ? Maybe<LayoutUnit>(content.Minimum)
           : size.IsMaxContent()  ? Maybe<LayoutUnit>(content.Maximum)
           : size.IsFitContent()
             ? Maybe<LayoutUnit>(std::max(content.Minimum, std::min(content.Maximum, available)))
             : null;
  }

  template <typename TSize>
  Maybe<LayoutUnit> BoxLayout::TableContentHeight(const ElementBox &table, const TSize &size,
                                                  LayoutUnit borderAndPadding,
                                                  Maybe<LayoutUnit> containingBlockHeight) noexcept
  {
    const auto &style = table.Style();
    auto lengthPercentage = size.TryLengthPercentage();
    if (!lengthPercentage)
    {
      return {};
    }
    auto *element = _tree.GeneratingElement(table);
    auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    auto isHTMLTable = htmlElement && Is<HTMLTableElement>(*htmlElement);
    auto isBorderBox = style.BoxSizing() == css::computed::BoxSizing::BorderBox;
    if (auto fixed = size.TryFixed())
    {
      return css::ToUsed<LayoutUnit>(*fixed, style.UsedZoomForLength())
             - (isHTMLTable || isBorderBox ? borderAndPadding : 0_lu);
    }
    if (!containingBlockHeight)
    {
      return null;
    }
    return css::ToUsed<LayoutUnit>(*lengthPercentage, *containingBlockHeight, style.UsedZoomForLength())
           - (isBorderBox ? borderAndPadding : 0_lu);
  }

  template <typename TSize>
  Maybe<LayoutUnit> BoxLayout::TableSpecifiedWidth(const ElementBox &table, const TSize &size,
                                                   LayoutUnit containingBlockWidth,
                                                   LayoutUnit borderAndPadding) noexcept
  {
    const auto &style = table.Style();
    auto lengthPercentage = size.TryLengthPercentage();
    if (!lengthPercentage)
    {
      return {};
    }
    auto width = css::ToUsed<LayoutUnit>(*lengthPercentage, containingBlockWidth, style.UsedZoomForLength());
    auto *element = _tree.GeneratingElement(table);
    auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    if (!(htmlElement && Is<HTMLTableElement>(*htmlElement))
        && style.BoxSizing() == css::computed::BoxSizing::ContentBox)
    {
      width += borderAndPadding;
    }
    return width;
  }

  template <typename TLayOut>
  BoxLayout::LaidOutFloatAvoider
    BoxLayout::LayoutBesideFloats(const ElementBox &parent, const ElementBox &child, LayoutUnit width,
                                  LayoutUnit contentLeft, LayoutUnit top, LaidOutBlockBox laidOut,
                                  Maybe<LayoutUnit> laidOutWidth, const PlacedFloats &placedFloats,
                                  TLayOut layOut) noexcept
  {
    auto laidOutTop = top;
    for (auto height = 0_lu;;)
    {
      auto placement = AvoidFloats(parent, child, null, width, contentLeft, top, height, placedFloats);
      if (placement.Top != top)
      {
        // Nothing so high fits there at all.
        height = 0_lu;
        top = placement.Top;
      }
      if (top != laidOutTop || placement.BorderBoxWidth != laidOutWidth)
      {
        laidOut = layOut(top, placement.BorderBoxWidth);
        laidOutTop = laidOut.Fragment.BorderBoxRect.Y();
        laidOutWidth = placement.BorderBoxWidth;
        if (laidOutTop != top)
        {
          // It went to the next column, beside what floats are there.
          height = 0_lu;
          top = laidOutTop;
          continue;
        }
      }
      auto size = laidOut.Fragment.BorderBoxRect.Size();
      auto fitted =
        AvoidFloats(parent, child, size.Width(), width, contentLeft, top, size.Height(), placedFloats);
      if (fitted.Top == top && fitted.BorderBoxWidth == placement.BorderBoxWidth)
      {
        return {krys::move(laidOut), LayoutPoint(fitted.Left, top)};
      }
      if (size.Height() > height)
      {
        height = size.Height();
        continue;
      }
      auto next = NextFloatBottom(parent, top, placedFloats);
      if (!next)
      {
        return {krys::move(laidOut), LayoutPoint(fitted.Left, top)};
      }
      height = 0_lu;
      top = *next;
    }
  }

  template <typename TSize>
  Maybe<LayoutUnit> BoxLayout::IntrinsicKeywordWidth(const ElementBox &box, const TSize &size,
                                                     LayoutUnit available) noexcept
  {
    if (size.IsFillAvailable())
    {
      return std::max(0_lu, available);
    }
    if (!size.IsMinContent() && !size.IsMaxContent() && !size.IsFitContent())
    {
      return null;
    }
    auto widths = PreferredContentWidths(box);
    if (size.IsMinContent())
    {
      return widths.Minimum;
    }
    if (size.IsMaxContent())
    {
      return widths.Maximum;
    }
    return std::max(widths.Minimum, std::min(widths.Maximum, available));
  }

  IntrinsicWidths BoxLayout::LimitIntrinsicWidths(const ElementBox &box, const IntrinsicWidths &widths,
                                                  const css::computed::MinimumSize &minimum,
                                                  const css::computed::MaximumSize &maximum,
                                                  const auto &contentWidthFromStyle) noexcept
  {
    auto limit = [&](LayoutUnit width, LayoutUnit available)
    {
      auto used = [&](const auto &size, Maybe<LayoutUnit> basis)
      {
        auto fixed = contentWidthFromStyle(size, basis);
        return fixed || size.IsFillAvailable() ? fixed : IntrinsicKeywordWidth(box, size, available);
      };
      return BlockLayoutClamp(width, used(minimum, 0_lu), used(maximum, null));
    };
    return {limit(widths.Minimum, 0_lu), limit(widths.Maximum, LayoutUnit::Max())};
  }

  auto BoxLayout::InOwnAxes(const ElementBox &box, const auto &measure) noexcept
  {
    if (!BlockLayoutIsOrthogonal(box) || _orthogonalEdges.contains(&box))
    {
      return measure();
    }
    _orthogonalEdges.insert_or_assign(
      &box, ResolveBlockLayoutBoxEdges(box.Style(), 0_lu, box.Style().GetWritingMode()));
    // The heights known are along its flow's axes.
    auto result = WithKnownHeights(box, {}, measure);
    _orthogonalEdges.erase(&box);
    return result;
  }
}
