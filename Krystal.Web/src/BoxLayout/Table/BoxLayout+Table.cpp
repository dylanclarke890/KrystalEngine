#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxQueries.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Floats/FloatQueries.hpp"
#include "Krystal.Web/BoxLayout/Positioned/RelativePosition.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"

#include <algorithm>
#include <ranges>
#include <utility>

namespace krys::web::layout
{
  bool BoxLayout::CollapsesInQuirksMode(const ElementBox &table, const TableGrid &grid) const noexcept
  {
    if (!_tree.GetDocument().InQuirksMode() || !grid.RowGroups.empty() || !grid.Captions.empty()
        || std::ranges::any_of(grid.Columns, &TableGridColumn::IsGroupWithColumns))
    {
      return false;
    }
    const auto *element = _tree.GeneratingElement(table);
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    return htmlElement && Is<HTMLTableElement>(*htmlElement);
  }

  BlockLayoutBoxEdges
    BoxLayout::UsedTableBoxEdges(const ElementBox &table, const TableGrid &grid,
                                 LayoutUnit containingBlockWidth,
                                 const Maybe<TableCollapsedBorders> &collapsed) const noexcept
  {
    auto edges = TableBoxEdges(table, containingBlockWidth, collapsed);
    if (CollapsesInQuirksMode(table, grid))
    {
      edges.Border = {};
    }
    return edges;
  }

  LaidOutBlockBox BoxLayout::LayoutTableBox(const ElementBox &table, LayoutUnit containingBlockWidth,
                                            Maybe<LayoutUnit> containingBlockHeight, LayoutUnit contentLeft,
                                            LayoutUnit top, Maybe<LayoutUnit> borderBoxWidthBesideFloats,
                                            Maybe<LayoutUnit> givenWidth, Maybe<LayoutUnit> givenHeight,
                                            bool measuresContentHeight) noexcept
  {
    // FIXME: visibility: collapse on columns and column groups, which the render tree ignores.
    const auto &style = table.Style();
    auto grid = BuildTableGrid(_tree, table);
    auto collapsed = ResolveTableCollapsedBorders(table, grid);
    auto edges = UsedTableBoxEdges(table, grid, containingBlockWidth, collapsed);
    if (auto orthogonal = _orthogonalEdges.find(&table); orthogonal != _orthogonalEdges.end())
    {
      edges.Margin = orthogonal->second.Margin;
    }
    auto &[margin, border, padding, scrollbar] = edges;
    auto borderAndPadding = edges.HorizontalBorderAndPadding();
    auto widths = TableIntrinsicWidths(table, grid);
    auto spacing = TableBorderSpacing(style);

    // Its width: the specified one, or else as much of the containing block as its columns would take,
    // within min-width and max-width but at least its minimum.
    // A width it's given, as a flex item's border box, is its own, even below its minimum, as the render
    // tree has it.
    // An absolutely positioned table's is the space between its insets, but no more than its containing
    // block has.
    auto stretchedWidth = StretchedWidth(table, containingBlockWidth, margin);
    auto available = borderBoxWidthBesideFloats.value_or(
      std::min(stretchedWidth, containingBlockWidth - margin.Left - margin.Right));
    auto widthFromStyle = [&](const auto &size)
    {
      auto specified = TableSpecifiedWidth(table, size, containingBlockWidth, borderAndPadding);
      return specified ? specified : TableKeywordWidth(size, widths.Widths, available);
    };
    auto width = 0_lu;
    // With a ratio, an auto width comes from its height, if that's specified, and an auto height from its
    // width.
    // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
    auto aspectRatio = BlockLayoutAspectRatioOf(table, edges);
    if (givenWidth)
    {
      width = *givenWidth;
    }
    else
    {
      auto specified = widthFromStyle(style.LogicalWidth());
      if (!specified && aspectRatio)
      {
        auto height = givenHeight
                        ? Maybe<LayoutUnit>(*givenHeight - edges.VerticalBorderAndPadding())
                        : TableContentHeight(table, style.LogicalHeight(), edges.VerticalBorderAndPadding(),
                                             containingBlockHeight);
        specified = height
                      ? Maybe<LayoutUnit>(aspectRatio->WidthFor(*height + edges.VerticalBorderAndPadding()))
                      : null;
      }
      width =
        specified
          ? *specified
          : std::min(std::max(0_lu, available),
                     std::max(widths.ScaledWidth + widths.BordersPaddingAndSpacing, widths.Widths.Maximum));
      width = BlockLayoutClamp(width, widths.Widths.Minimum, widthFromStyle(style.LogicalMaxWidth()));
      width = BlockLayoutClamp(width, widthFromStyle(style.LogicalMinWidth()), null);
    }
    // A float's, an inline table's and a flex item's auto margins are 0.
    if (!table.IsFloatingPositioned() && !table.IsInlineTableBox() && !table.IsFlexItem()
        && !table.IsGridItem() && !table.IsOutOfFlowPositioned() && !IsMathItem(table))
    {
      SolveBlockLayoutInlineMargins(table, margin, containingBlockWidth, width);
    }
    else if (auto remaining = containingBlockWidth - margin.Left - width - margin.Right;
             remaining > 0 && !table.IsFloatingPositioned() && !table.IsInlineTableBox()
             && !table.IsFlexItem())
    {
      auto leftIsAuto = BlockLayoutMargin(table, LogicalBoxSide::LogicalLeft).IsAuto();
      auto rightIsAuto = BlockLayoutMargin(table, LogicalBoxSide::LogicalRight).IsAuto();
      if (leftIsAuto && rightIsAuto)
      {
        margin.Left = remaining / 2;
        margin.Right = remaining - margin.Left;
      }
      else if (leftIsAuto)
      {
        margin.Left = remaining;
      }
    }

    // The columns' positions, each after the spacing before it.
    auto columnsWidth = (width - widths.BordersPaddingAndSpacing).ToFloat();
    List<LayoutUnit> columnPositions;
    if (css::computed::IsFixedTableLayout(style))
    {
      columnPositions =
        FixedTableColumnPositions(grid, widths.Columns, columnsWidth, spacing.Width().ToFloat());
    }
    else
    {
      DistributeTableColumnWidths(widths.Columns, columnsWidth, widths.HasPercent);
      columnPositions.push_back(0_lu);
      for (const auto &column : widths.Columns)
      {
        columnPositions.push_back(columnPositions.back() + LayoutUnit::FromFloatCeil(column.Computed)
                                  + spacing.Width());
      }
    }

    auto contentWidth = std::max(0_lu, width - edges.HorizontalBorderAndPadding());
    auto &geometry = _layoutState->EnsureGeometryForBox(table);
    SetBlockLayoutGeometryEdges(geometry, edges);
    geometry.SetContentBoxWidth(contentWidth);
    geometry.SetContentBoxHeight(0_lu);
    geometry.SetTopLeft({contentLeft + margin.Left, top});

    BoxFragment fragment;
    fragment.GeneratingBox = ShareCheckedPtr<const Box>(&table);
    auto collapsesInQuirksMode = CollapsesInQuirksMode(table, grid);
    fragment.PaintsOwnBorders = !collapsed && !collapsesInQuirksMode;
    if (collapsed)
    {
      fragment.EnsureRareData().CollapsedBorder =
        RectEdges<LayoutUnit> {border.Top, border.Right, border.Bottom, border.Left};
    }
    // The column flow it's in, if it's in one.
    auto *columns = PaginatingColumns(table);
    auto columnFlowTop = columns ? FlowTopOf(table) : 0_lu;
    // Captions go above or below the table box, as wide as the table.
    auto tableHeight = 0_lu;
    auto layoutCaptions = [&](css::computed::CaptionSide side)
    {
      for (const auto *caption : grid.Captions)
      {
        if (caption->Style().CaptionSide() != side)
        {
          continue;
        }
        auto captionMarginTop = ResolveBlockLayoutBoxEdges(*caption, width).Margin.Top;
        auto layOut = [&](LayoutUnit captionTop)
        {
          auto captionFloats = CreateBlockLayoutFloats(*caption);
          return LayoutBlockBox(*caption, {.ContainingBlockWidth = width, .Top = captionTop}, captionFloats);
        };
        auto relativeOffset = RelativePositionOffset(*caption, width, null);
        auto laidOut = LaidOutBlockBox {};
        if (columns)
        {
          auto undo = [&, lineClamp = _lineClamp, textBoxTrim = _textBoxTrim]
          {
            _lineClamp = lineClamp;
            _textBoxTrim = textBoxTrim;
          };
          columns->ParallelBoxes.push_back(caption);
          laidOut =
            LayoutInColumns(columns->Flow, *caption, width, columnFlowTop, tableHeight + captionMarginTop,
                            tableHeight > 0 ? BreakAppeal::Allowed : BreakAppeal::LastResort, layOut, undo);
          columns->ParallelBoxes.pop_back();
          columns->Placements.Blocks[caption].RelativeOffset = relativeOffset;
          auto bottom = columns->Flow.Continue(columnFlowTop + laidOut.Fragment.BorderBoxRect.MaxY());
          tableHeight = columns->Flow.EndOfMargin(bottom, bottom + laidOut.Margin.Bottom) - columnFlowTop;
        }
        else
        {
          laidOut = layOut(tableHeight + captionMarginTop);
          tableHeight += laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
        }
        laidOut.Fragment.BorderBoxRect.Move(relativeOffset);
        fragment.Children.push_back(krys::move(laidOut.Fragment));
      }
    };
    layoutCaptions(css::computed::CaptionSide::Top);
    auto tableBoxTop = tableHeight;
    auto contentTop = tableBoxTop + border.Top + padding.Top;
    // The baseline: the first row's, or the bottom of its cells' content, or its top if it has no cells.
    auto tableBaseline = Maybe<LayoutUnit> {};
    // The same for its last row.
    auto lastTableBaseline = Maybe<LayoutUnit> {};
    auto hasBaselineRow = false;
    auto rowGroupTop = contentTop;
    // Each cell's border box in the table, for its collapsed borders.
    List<List<LayoutRect>> cellRects;

    // Each row group's cells laid out at their columns' widths, and its rows' positions and baselines.
    struct RowGroupLayout
    {
      List<LaidOutBlockBox> Cells;
      List<BlockLayoutBoxEdges> CellEdges;
      /// @brief Where the row group starts in the table, in a column flow.
      LayoutUnit Top;

      List<LayoutUnit> RowPositions;
      List<LayoutUnit> RowEnds;
      List<LayoutUnit> RowBaselines;

      /// @brief How far a column flow has laid out each cell's content below its edges, to align it.
      List<LayoutUnit> ContentOffsets;
      List<TableRowHeight> RowHeights;
    };

    List<RowGroupLayout> rowGroupLayouts;
    // Rows that come out as they last did are taken from the last layout, so cells that were kept are only
    // measured until it's known which rows aren't.
    const auto tableWritingMode = style.GetWritingMode();
    const auto keepsRows = !collapsed && !columns && grid.Columns.empty() && tableWritingMode.IsHorizontal()
                           && !tableWritingMode.IsBlockFlipped();
    auto totalRowGroupHeight = 0_lu;
    for (size_t group = 0; group < grid.RowGroups.size(); ++group)
    {
      const auto &rowGroup = grid.RowGroups[group];
      auto &rowGroupLayout = rowGroupLayouts.emplace_back();
      auto &cells = rowGroupLayout.Cells;
      auto &cellEdges = rowGroupLayout.CellEdges;
      cells.reserve(rowGroup.Cells.size());
      cellEdges.reserve(rowGroup.Cells.size());
      for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
      {
        const auto &cell = rowGroup.Cells[index];
        auto cellWidth =
          columnPositions[cell.Column + cell.ColumnSpan] - columnPositions[cell.Column] - spacing.Width();
        const auto &newCellEdges =
          cellEdges.emplace_back(TableCellBoxEdges(*cell.Box, contentWidth, collapsed, group, index));
        auto unusedFloats = CreateBlockLayoutFloats(*cell.Box);
        cells.push_back(LayoutBlockBox(
          *cell.Box,
          {.ContainingBlockWidth = contentWidth,
           .ContentWidth = std::max(0_lu, cellWidth - newCellEdges.HorizontalBorderAndPadding()),
           .Borders = newCellEdges.Border,
           .OnlyMeasures = keepsRows},
          unusedFloats));
        if (!BlockLayoutIsOrthogonal(*cell.Box))
        {
          // Its borders and padding don't widen a column of a fixed table layout.
          cells.back().Fragment.BorderBoxRect.SetWidth(cellWidth);
        }
      }

      // The cells in each row, by column.
      auto rowCount = rowGroup.Rows.size();
      const auto rowStarts = TableRowStarts(rowGroup);
      List<List<size_t>> rowCells(rowCount);
      for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
      {
        const auto &cell = rowGroup.Cells[index];
        for (auto row = cell.Row; row < cell.Row + cell.RowSpan; ++row)
        {
          rowCells[row].push_back(index);
        }
      }
      for (auto &indices : rowCells)
      {
        std::ranges::stable_sort(indices, {}, [&](size_t index) { return rowGroup.Cells[index].Column; });
      }

      // Each row as high as its specified height, its highest cell, and what its baseline-aligned cells
      // need above and below the row's baseline, with the spacing after it (and before the first). A cell
      // spanning rows then shares what more it needs between them, as other browsers do; the render tree
      // gives it all to the last of them (webkit.org/b/52185).
      // @see https://github.com/w3c/csswg-drafts/issues/4418
      auto &rowPositions = rowGroupLayout.RowPositions;
      rowPositions.push_back(group ? 0_lu : spacing.Height());
      auto &rowBaselines = rowGroupLayout.RowBaselines;
      rowBaselines.resize(rowCount);
      auto rowSizingHeight = [&](size_t index)
      {
        return TableCellHeight(*rowGroup.Cells[index].Box, cells[index], cellEdges[index]);
      };
      List<LayoutUnit> rowHeights(rowCount);
      List<bool> rowIsConstrained(rowCount);
      List<bool> rowStartsSpan(rowCount);
      for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
      {
        // Its own and its single-row cells' specified heights; a percentage counts only once the table's
        // height is shared out.
        List<const ElementBox *> singleRowCells;
        for (auto index = rowStarts[rowIndex]; index < rowStarts[rowIndex + 1]; ++index)
        {
          const auto &cell = rowGroup.Cells[index];
          if (cell.RowSpan == 1)
          {
            singleRowCells.push_back(cell.Box);
          }
          rowStartsSpan[rowIndex] = rowStartsSpan[rowIndex] || cell.RowSpan > 1;
        }
        const auto &rowHeight = rowGroupLayout.RowHeights.emplace_back(
          TableRowSpecifiedHeight(*rowGroup.Rows[rowIndex], singleRowCells));
        rowIsConstrained[rowIndex] = rowHeight.Fixed && !rowHeight.Percent;
        auto &height = rowHeights[rowIndex];
        height = std::max(LayoutUnit(rowHeight.Percent ? 0.f : rowHeight.Fixed.value_or(0.f)), 0_lu);

        auto size = TableRowSize {.Height = height};
        for (auto index : rowCells[rowIndex])
        {
          const auto &cell = rowGroup.Cells[index];
          if (cell.Row == rowIndex)
          {
            AddTableCellToRow(size, *cell.Box, cells[index], cellEdges[index], cell.RowSpan > 1);
          }
        }
        height = size.Height;
        rowBaselines[rowIndex] = size.Baseline;
      }

      // Each spanning cell, those spanning fewer rows first, shares the height it needs past its rows'
      // and the spacing between them: between the rows after its first that start spanning cells of their
      // own, or else in proportion to their heights between the rows that have some and no fixed height,
      // or the last row if none has any, or else the rows that have some.
      List<size_t> spanningCells;
      for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
      {
        if (rowGroup.Cells[index].RowSpan > 1)
        {
          spanningCells.push_back(index);
        }
      }
      std::ranges::stable_sort(spanningCells,
                               [&](size_t a, size_t b)
                               {
                                 const auto &first = rowGroup.Cells[a];
                                 const auto &second = rowGroup.Cells[b];
                                 return std::pair(first.RowSpan, first.Row)
                                        < std::pair(second.RowSpan, second.Row);
                               });
      for (auto index : spanningCells)
      {
        const auto &cell = rowGroup.Cells[index];
        auto first = cell.Row;
        auto last = cell.Row + cell.RowSpan - 1;
        auto total = 0_lu;
        List<size_t> startingSpans;
        List<size_t> unconstrainedNonEmpty;
        List<size_t> nonEmpty;
        auto unconstrainedNonEmptyHeight = 0_lu;
        for (auto row = first; row <= last; ++row)
        {
          total += rowHeights[row];
          if (row != first && rowStartsSpan[row])
          {
            startingSpans.push_back(row);
          }
          if (rowHeights[row] > 0)
          {
            nonEmpty.push_back(row);
            if (!rowIsConstrained[row])
            {
              unconstrainedNonEmpty.push_back(row);
              unconstrainedNonEmptyHeight += rowHeights[row];
            }
          }
        }
        auto extra = rowSizingHeight(index) - spacing.Height() * static_cast<int32>(cell.RowSpan - 1) - total;
        if (extra <= 0)
        {
          continue;
        }
        // Shares @p extra between @p rows, each its share of @p whole by @p part, the last the rest.
        auto share = [&](const List<size_t> &rows, auto part, LayoutUnit whole)
        {
          auto remaining = extra;
          for (auto row : rows)
          {
            auto delta = LayoutUnit::FromRawValue(static_cast<int32>(
              static_cast<int64>(extra.RawValue()) * part(row).RawValue() / std::max(whole.RawValue(), 1)));
            rowHeights[row] += delta;
            remaining -= delta;
          }
          rowHeights[rows.back()] += remaining;
        };
        if (!startingSpans.empty())
        {
          auto count = LayoutUnit(static_cast<int32>(startingSpans.size()));
          share(startingSpans, [](size_t) { return 1_lu; }, count);
        }
        else if (!unconstrainedNonEmpty.empty())
        {
          share(
            unconstrainedNonEmpty, [&](size_t row) { return rowHeights[row]; }, unconstrainedNonEmptyHeight);
        }
        else if (nonEmpty.empty())
        {
          rowHeights[last] += extra;
        }
        else
        {
          share(nonEmpty, [&](size_t row) { return rowHeights[row]; }, total);
        }
      }
      for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
      {
        rowPositions.push_back(rowPositions[rowIndex] + rowHeights[rowIndex] + spacing.Height());
      }
      // A row with visibility: collapse takes no height, nor spacing.
      for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
      {
        if (rowGroup.Rows[rowIndex]->Style().Visibility() == css::computed::Visibility::Collapse)
        {
          if (auto delta = rowPositions[rowIndex + 1] - rowPositions[rowIndex]; delta > 0)
          {
            for (auto later = rowIndex + 1; later <= rowCount; ++later)
            {
              rowPositions[later] -= delta;
            }
          }
        }
      }
      totalRowGroupHeight += rowPositions.back();
    }

    // A specified height gives the first body's rows the height they don't take, or else a table with no
    // rows that height.
    auto verticalBorderAndPadding = edges.VerticalBorderAndPadding();
    // What a height it's given, as a flex item's border box, or fills its containing block with, leaves
    // of it, which takes in its captions, above and below it, and its borders and padding.
    auto heightInside = [&](LayoutUnit height)
    {
      auto captionsBelow = 0_lu;
      for (const auto *caption : grid.Captions)
      {
        if (caption->Style().CaptionSide() == css::computed::CaptionSide::Bottom)
        {
          auto captionFloats = CreateBlockLayoutFloats(*caption);
          auto laidOut = LayoutBlockBox(*caption, {.ContainingBlockWidth = width}, captionFloats);
          captionsBelow +=
            laidOut.Margin.Top + laidOut.Fragment.BorderBoxRect.Height() + laidOut.Margin.Bottom;
        }
      }
      return std::max(0_lu, height - verticalBorderAndPadding - tableBoxTop - captionsBelow);
    };
    auto heightFromStyle = [&](const auto &size)
    {
      if (size.IsFillAvailable())
      {
        auto stretched = StretchedHeight(table, containingBlockHeight, margin);
        return stretched ? Maybe<LayoutUnit>(heightInside(*stretched)) : null;
      }
      return TableContentHeight(table, size, verticalBorderAndPadding, containingBlockHeight);
    };
    // A flex item's main size is what it's flexed to, whatever its style says, and its grid's alone.
    auto isFlexedHeight = givenHeight && table.IsFlexItem()
                          && css::computed::IsColumnDirection(table.Parent().Style().FlexDirection())
                               != BlockLayoutIsOrthogonal(table);
    auto specifiedHeight = measuresContentHeight ? 0_lu
                           : isFlexedHeight ? std::max(0_lu, *givenHeight - verticalBorderAndPadding)
                                            : std::max(heightFromStyle(style.LogicalHeight()).value_or(0_lu),
                                                       givenHeight ? heightInside(*givenHeight) : 0_lu);
    if (aspectRatio && !TableSpecifiesHeight(table) && !givenHeight)
    {
      specifiedHeight = std::max(0_lu, aspectRatio->HeightFor(width) - verticalBorderAndPadding);
    }
    if (!measuresContentHeight)
    {
      specifiedHeight = BlockLayoutClamp(specifiedHeight, heightFromStyle(style.LogicalMinHeight()),
                                         heightFromStyle(style.LogicalMaxHeight()));
    }
    if (auto extra = specifiedHeight - totalRowGroupHeight; extra > 0 && grid.FirstBody)
    {
      const auto &body = grid.RowGroups[*grid.FirstBody];
      DistributeExtraTableRowHeight(rowGroupLayouts[*grid.FirstBody].RowPositions,
                                    rowGroupLayouts[*grid.FirstBody].RowHeights, extra,
                                    body.RowGroup->NextSibling() != nullptr);
    }

    for (auto &rowGroupLayout : rowGroupLayouts)
    {
      for (size_t row = 0; row + 1 < rowGroupLayout.RowPositions.size(); ++row)
      {
        rowGroupLayout.RowEnds.push_back(rowGroupLayout.RowPositions[row + 1] - spacing.Height());
      }
    }
    if (columns)
    {
      // Each row goes where the column flow puts it, and is as high as its cells come to be there.
      // @see https://drafts.csswg.org/css-tables-3/#fragmentation
      auto &columnFlow = columns->Flow;
      tableBoxTop = columnFlow.Place(columnFlowTop + tableBoxTop, border.Top + padding.Top,
                                     tableBoxTop > 0 ? BreakAppeal::Allowed : BreakAppeal::LastResort)
                    - columnFlowTop;
      contentTop = tableBoxTop + border.Top + padding.Top;
      rowGroupTop = contentTop;
      if (ClonesDecorations(table))
      {
        columnFlow.BeginClone(border.Top + padding.Top, border.Bottom + padding.Bottom,
                              columnFlowTop + contentTop, null, false);
      }
      List<ColumnRow> rows;
      List<List<LayoutUnit>> cellTops;
      auto groupTop = contentTop;
      for (size_t group = 0; group < grid.RowGroups.size(); ++group)
      {
        const auto &rowGroup = grid.RowGroups[group];
        auto &rowGroupLayout = rowGroupLayouts[group];
        auto firstRow = rows.size();
        // Its rows are placed from the table's top until they're all there.
        SetTablePartGeometry(*rowGroup.RowGroup, LayoutRect {});
        for (size_t rowIndex = 0; rowIndex < rowGroup.Rows.size(); ++rowIndex)
        {
          const auto &rowBox = *rowGroup.Rows[rowIndex];
          SetTablePartGeometry(rowBox, LayoutRect {});
          auto isCollapsed =
            rowBox.Style().Visibility() == css::computed::Visibility::Collapse
            || rowGroup.RowGroup->Style().Visibility() == css::computed::Visibility::Collapse;
          auto rowTop = rowGroupLayout.RowPositions[rowIndex];
          auto &row = rows.emplace_back(ColumnRow {
            groupTop + rowTop, std::max(rowGroupLayout.RowEnds[rowIndex] - rowTop, 0_lu), isCollapsed});
          row.BreakBefore = ColumnBreakOf(rowBox.Style().BreakBefore());
          row.BreakAfter = ColumnBreakOf(rowBox.Style().BreakAfter());
          if (!rowIndex)
          {
            row.BreakBefore =
              std::max(row.BreakBefore, ColumnBreakOf(rowGroup.RowGroup->Style().BreakBefore()));
          }
          if (rowIndex + 1 == rowGroup.Rows.size())
          {
            row.BreakAfter = std::max(row.BreakAfter, ColumnBreakOf(rowGroup.RowGroup->Style().BreakAfter()));
          }
        }
        auto &tops = cellTops.emplace_back(rowGroup.Cells.size());
        rowGroupLayout.ContentOffsets.resize(rowGroup.Cells.size());
        for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
        {
          const auto &cell = rowGroup.Cells[index];
          auto &laidOut = rowGroupLayout.Cells[index];
          const auto &cellEdges = rowGroupLayout.CellEdges[index];
          auto cellHeight = std::max(rowGroupLayout.RowEnds[cell.Row + cell.RowSpan - 1]
                                       - rowGroupLayout.RowPositions[cell.Row],
                                     0_lu);
          auto isOrthogonal = BlockLayoutIsOrthogonal(*cell.Box);
          auto offset = isOrthogonal ? 0_lu
                                     : TableCellContentOffset(*cell.Box, laidOut, cellEdges, cellHeight,
                                                              rowGroupLayout.RowBaselines[cell.Row]);
          auto cellWidth =
            columnPositions[cell.Column + cell.ColumnSpan] - columnPositions[cell.Column] - spacing.Width();
          auto &row = rows[firstRow + cell.Row];
          tops[index] = row.Top;
          laidOut.Fragment.BorderBoxRect = LayoutRect(
            0_lu, row.Top, isOrthogonal ? cellWidth : laidOut.Fragment.BorderBoxRect.Width(), cellHeight);
          auto &item = row.Items.emplace_back(ColumnRowItem {cell.Box, &laidOut.Fragment, &tops[index],
                                                             &laidOut.FirstBaseline, &laidOut.LastBaseline});
          item.ContainingBlockWidth = contentWidth;
          item.IsStretched = true;
          item.LastRow = firstRow + cell.Row + cell.RowSpan - 1;
          item.CellEdges = cellEdges;
          item.AlignedContentOffset = offset;
          item.ContentOffset = &rowGroupLayout.ContentOffsets[index];
        }
        groupTop += rowGroupLayout.RowPositions.back();
      }
      if (!rows.empty())
      {
        auto end =
          columnFlowTop + PlaceRowsInColumns(*columns, table, rows.front().Top, rows, tableBoxTop > 0);
        end = columnFlow.EndOfMargin(end, end + spacing.Height()) - columnFlowTop;
        // Where they are in their row groups, each of which ends with its last row.
        for (size_t group = grid.RowGroups.size(), next = rows.size(); group-- > 0;)
        {
          auto &rowGroupLayout = rowGroupLayouts[group];
          auto rowCount = grid.RowGroups[group].Rows.size();
          auto firstRow = next - rowCount;
          auto groupStart = !group ? contentTop : rowCount ? rows[firstRow].Top : end;
          for (size_t row = 0; row < rowCount; ++row)
          {
            rowGroupLayout.RowPositions[row] = rows[firstRow + row].Top - groupStart;
            rowGroupLayout.RowEnds[row] = rowGroupLayout.RowPositions[row] + rows[firstRow + row].Height;
          }
          rowGroupLayout.Top = groupStart;
          rowGroupLayout.RowPositions.back() =
            rowCount ? std::min(end - groupStart, rowGroupLayout.RowEnds.back() + spacing.Height())
                     : end - groupStart;
          end = groupStart;
          next = firstRow;
        }
      }
    }

    // Relatively positioned parts of it are offset in its content box.
    auto offsetsBasis = specifiedHeight > 0 ? Maybe<LayoutUnit>(specifiedHeight) : null;
    // Those containing absolutely positioned boxes have no borders or padding of their own.
    auto placeOutOfFlowBoxes = [&](const ElementBox &part, BoxFragment &partFragment)
    {
      if (part.IsContainingBlockForOutOfFlowPosition())
      {
        PlaceOutOfFlowBoxes(part, partFragment,
                            LayoutRect(LayoutPoint {}, partFragment.BorderBoxRect.Size()));
      }
    };
    for (size_t group = 0; group < grid.RowGroups.size(); ++group)
    {
      const auto &rowGroup = grid.RowGroups[group];
      auto rowCount = rowGroup.Rows.size();
      auto &cells = rowGroupLayouts[group].Cells;
      const auto &cellEdges = rowGroupLayouts[group].CellEdges;
      const auto &rowPositions = rowGroupLayouts[group].RowPositions;
      const auto &rowEnds = rowGroupLayouts[group].RowEnds;
      auto &rowBaselines = rowGroupLayouts[group].RowBaselines;
      // The row group spans the table's content box, and its rows it; each cell stretches to the rows it
      // spans, with its content moved down to align it in there, in the fragment of the row it starts in.
      if (columns)
      {
        rowGroupTop = rowGroupLayouts[group].Top;
      }
      BoxFragment rowGroupFragment;
      rowGroupFragment.Children.reserve(rowCount);
      rowGroupFragment.GeneratingBox = ShareCheckedPtr<const Box>(rowGroup.RowGroup);
      rowGroupFragment.PaintsOwnBorders = false;
      rowGroupFragment.PaintsOwnBackground = false;
      auto cellContentBottom = Maybe<LayoutUnit> {};
      auto lastCellContentBottom = Maybe<LayoutUnit> {};
      auto &groupCellRects = cellRects.emplace_back(rowGroup.Cells.size());
      rowGroupFragment.BorderBoxRect =
        LayoutRect(border.Left + padding.Left, rowGroupTop, contentWidth, rowPositions.back());
      SetTablePartGeometry(*rowGroup.RowGroup, rowGroupFragment.BorderBoxRect);
      // A row's or row group's images are positioned in it, less the border spacing at its ends, as the
      // render tree has them.
      auto ends = spacing.Width();
      auto groupTop = group ? 0_lu : spacing.Height();
      rowGroupFragment.EnsureRareData().CellsBackgroundRect = LayoutRect(
        ends, groupTop, contentWidth - ends - ends, rowPositions.back() - groupTop - spacing.Height());
      const auto rowStarts = TableRowStarts(rowGroup);
      List<bool> isSpanned(rowCount);
      for (const auto &cell : rowGroup.Cells)
      {
        for (size_t offset = 0; cell.RowSpan > 1 && offset < cell.RowSpan; ++offset)
        {
          isSpanned[cell.Row + offset] = true;
        }
      }
      for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
      {
        const auto &row = *rowGroup.Rows[rowIndex];
        // A collapsed row, or any row of a collapsed row group, is 0 high.
        auto rowHeight = row.Style().Visibility() == css::computed::Visibility::Collapse
                             || rowGroup.RowGroup->Style().Visibility() == css::computed::Visibility::Collapse
                           ? 0_lu
                           : rowEnds[rowIndex] - rowPositions[rowIndex];
        // The first and last give the row group's baselines from what's in them.
        const auto keepsRow =
          keepsRows && rowIndex && rowIndex + 1 < rowCount && !isSpanned[rowIndex] && !row.IsPositioned()
          && !row.IsContainingBlockForOutOfFlowPosition()
          && row.Style().Visibility() != css::computed::Visibility::Collapse
          && rowGroup.RowGroup->Style().Visibility() != css::computed::Visibility::Collapse;
        const auto rowCells =
          std::ranges::subrange(cells.begin() + static_cast<ptrdiff_t>(rowStarts[rowIndex]),
                                cells.begin() + static_cast<ptrdiff_t>(rowStarts[rowIndex + 1]));
        const auto rowRect = LayoutRect(0_lu, rowPositions[rowIndex], contentWidth, rowHeight);
        auto cachedRow = CachedLayout::TableRow {.ColumnPositions = {},
                                                 .ColumnSpans = {},
                                                 .Spacing = spacing.Width(),
                                                 .Baseline = rowBaselines[rowIndex],
                                                 .IsLeftToRight = tableWritingMode.IsBidiLTR()};
        if (auto *cached = keepsRow ? &row.EnsureCachedLayout() : row.ExistingCachedLayout())
        {
          if (cached->IsTaken)
          {
            // It's laid out again, and where the last layout's fragment went may be gone.
            row.ForgetLastBlocks();
            cached->IsTaken = false;
          }
          cached->ThisBlock = null;
          if (!keepsRow)
          {
            cached->LastBlock = null;
          }
          else
          {
            cachedRow.ColumnPositions.append_range(columnPositions);
            for (auto index = rowStarts[rowIndex]; index < rowStarts[rowIndex + 1]; ++index)
            {
              cachedRow.ColumnSpans.push_back(rowGroup.Cells[index].ColSpanAttribute);
            }
          }
          if (cached->LastBlock && cached->LastBlock->Fragment
              && cached->LastBlock->ContainingBlockWidth == contentWidth
              && cached->LastBlock->Size == rowRect.Size() && cached->LastBlock->Row
              && cached->LastBlock->Row->Row == cachedRow
              && std::ranges::none_of(rowCells, &LaidOutBlockBox::HasContent))
          {
            auto rowFragment = TakeLastFragment(row);
            rowFragment.BorderBoxRect = rowRect;
            SetTablePartGeometry(row, rowRect);
            rowGroupFragment.Children.push_back(krys::move(rowFragment));
            continue;
          }
        }
        auto rowFragment = StartTableRow(row, rowRect, ends);
        rowFragment.Children.reserve(rowStarts[rowIndex + 1] - rowStarts[rowIndex]);
        for (auto index = rowStarts[rowIndex]; index < rowStarts[rowIndex + 1]; ++index)
        {
          const auto &cell = rowGroup.Cells[index];
          auto &laidOut = cells[index];
          auto isOrthogonal = BlockLayoutIsOrthogonal(*cell.Box);
          if (!laidOut.HasContent)
          {
            auto unusedFloats = CreateBlockLayoutFloats(*cell.Box);
            const auto cellWidth = laidOut.Fragment.BorderBoxRect.Width();
            laidOut = LayoutBlockBox(
              *cell.Box,
              {.ContainingBlockWidth = contentWidth,
               .ContentWidth = std::max(0_lu, cellWidth - cellEdges[index].HorizontalBorderAndPadding()),
               .Borders = cellEdges[index].Border},
              unusedFloats);
            laidOut.Fragment.BorderBoxRect.SetWidth(cellWidth);
          }
          // One that spans rows is only as high in a column flow as those were before it broke them, as
          // in Chrome.
          auto cellHeight = columns && cell.RowSpan > 1 && !isOrthogonal
                              ? laidOut.Fragment.BorderBoxRect.Height()
                              : rowEnds[cell.Row + cell.RowSpan - 1] - rowPositions[cell.Row];
          auto spannedWidth =
            columnPositions[cell.Column + cell.ColumnSpan] - columnPositions[cell.Column] - spacing.Width();
          if (!columns
              && (isOrthogonal ? cellHeight > laidOut.Fragment.BorderBoxRect.Height()
                               : TableCellResolvesPercentageHeights(*cell.Box, laidOut, cellHeight)))
          {
            // An orthogonal cell's lines are as long as its row is high. The percentage heights in
            // another are of its row's: it's laid out again that high, and may move the row's baseline.
            auto unusedFloats = CreateBlockLayoutFloats(*cell.Box);
            laidOut = LayoutBlockBox(
              *cell.Box,
              {.ContainingBlockWidth = contentWidth,
               .ContentWidth = std::max(0_lu, spannedWidth - cellEdges[index].HorizontalBorderAndPadding()),
               .ContentHeight = std::max(0_lu, cellHeight - cellEdges[index].VerticalBorderAndPadding()),
               .Borders = cellEdges[index].Border},
              unusedFloats);
            if (TableCellIsBaselineAligned(*cell.Box))
            {
              auto baseline = TableCellBaseline(laidOut, cellEdges[index]);
              if (baseline > cellEdges[index].Border.Top + cellEdges[index].Padding.Top)
              {
                rowBaselines[cell.Row] = std::max(rowBaselines[cell.Row], baseline);
              }
            }
          }
          auto cellWidth = laidOut.Fragment.BorderBoxRect.Width();
          auto offset = 0_lu;
          auto contentOffset = 0_lu;
          if (isOrthogonal)
          {
            // An orthogonal cell is as wide as its columns along its own block axis, which its content is
            // aligned along, as the render tree has it; it has no baseline in its row.
            const auto &verticalAlign = cell.Box->Style().VerticalAlign();
            auto extra = std::max(0_lu, spannedWidth - cellWidth);
            contentOffset = verticalAlign.IsMiddle() ? extra / 2 : verticalAlign.IsBottom() ? extra : 0_lu;
            cellWidth = spannedWidth;
          }
          else if (columns)
          {
            offset = rowGroupLayouts[group].ContentOffsets[index];
          }
          else
          {
            offset = TableCellContentOffset(*cell.Box, laidOut, cellEdges[index], cellHeight,
                                            rowBaselines[rowIndex]);
            contentOffset = offset;
          }
          const auto cellRect =
            LayoutRect((style.GetWritingMode().IsBidiLTR()
                          ? columnPositions[cell.Column]
                          : columnPositions.back() - columnPositions[cell.Column + cell.ColumnSpan])
                         + spacing.Width(),
                       // It's as high as its rows, whatever its content's height; in a collapsed one
                       // that can be below 0, as in the render tree, where it's invisible.
                       0_lu, cellWidth, cellHeight);
          PlaceTableCell(*cell.Box, laidOut.Fragment, cellEdges[index], cellRect, contentOffset, contentWidth,
                         offsetsBasis, collapsed.has_value(), columns);
          if (auto column = TableColumnAt(grid, cell.RealColumn))
          {
            laidOut.Fragment.EnsureRareData().TableColumn = column->Index;
          }
          if (auto contentHeight = laidOut.Fragment.ContentBoxRect.Height())
          {
            auto contentBottom = rowPositions[rowIndex] + offset + cellEdges[index].Border.Top
                                 + cellEdges[index].Padding.Top + contentHeight;
            if (rowIndex == 0)
            {
              cellContentBottom = std::max(cellContentBottom.value_or(contentBottom), contentBottom);
            }
            if (rowIndex + rowGroup.Cells[index].RowSpan >= rowCount)
            {
              lastCellContentBottom = std::max(lastCellContentBottom.value_or(contentBottom), contentBottom);
            }
          }
          groupCellRects[index] = cellRect;
          groupCellRects[index].Move(rowGroupFragment.BorderBoxRect.X(),
                                     rowGroupFragment.BorderBoxRect.Y() + rowPositions[rowIndex]);
          rowFragment.Children.push_back(krys::move(laidOut.Fragment));
        }
        placeOutOfFlowBoxes(row, rowFragment);
        rowFragment.ScrollableOverflow = TablePartOverflow(rowFragment);
        rowFragment.BorderBoxRect.Move(RelativePositionOffset(row, contentWidth, offsetsBasis));
        if (keepsRow)
        {
          auto &block = row.EnsureCachedLayout().ThisBlock.emplace();
          block.ContainingBlockWidth = contentWidth;
          block.Size = rowRect.Size();
          block.Row = SharedTableRow::Create(krys::move(cachedRow));
        }
        rowGroupFragment.Children.push_back(krys::move(rowFragment));
      }
      placeOutOfFlowBoxes(*rowGroup.RowGroup, rowGroupFragment);
      rowGroupFragment.ScrollableOverflow = TablePartOverflow(rowGroupFragment);
      rowGroupFragment.BorderBoxRect.Move(
        RelativePositionOffset(*rowGroup.RowGroup, contentWidth, offsetsBasis));
      if (rowCount && !hasBaselineRow)
      {
        // The first row group with rows gives the baseline.
        hasBaselineRow = true;
        auto rowGroupOffset = LayoutUnit(rowGroupTop.ToInt());
        if (rowBaselines[0])
        {
          tableBaseline = rowGroupOffset + rowPositions[0] + rowBaselines[0];
        }
        else if (cellContentBottom)
        {
          tableBaseline = rowGroupOffset + *cellContentBottom;
        }
        else if (!rowGroup.Rows[0]->FirstChild())
        {
          tableBaseline = rowGroupOffset;
        }
      }
      if (rowCount)
      {
        auto lastRowBaseline = rowBaselines.back()
                                 ? Maybe<LayoutUnit>(rowPositions[rowCount - 1] + rowBaselines.back())
                                 : lastCellContentBottom;
        lastTableBaseline =
          lastRowBaseline ? Maybe<LayoutUnit>(LayoutUnit(rowGroupTop.ToInt()) + *lastRowBaseline) : null;
      }
      rowGroupTop += rowPositions.back();
      fragment.Children.push_back(krys::move(rowGroupFragment));
    }
    if (grid.RowGroups.empty() && !collapsesInQuirksMode)
    {
      rowGroupTop += specifiedHeight;
      if (columns)
      {
        // Its columns break the height it has with no rows.
        rowGroupTop =
          columns->Flow.Fill(columnFlowTop + contentTop, columnFlowTop + rowGroupTop, true) - columnFlowTop;
      }
    }

    // Its columns, and its column groups around theirs.
    auto nextColumn = size_t {0};
    auto columnGroup = Maybe<size_t> {};
    for (const auto &entry : grid.Columns)
    {
      auto &column = fragment.EnsureRareData().TableColumns.emplace_back();
      column.GeneratingBox = ShareCheckedPtr<const Box>(entry.Box);
      if (entry.IsGroupWithColumns)
      {
        columnGroup = fragment.RareData().TableColumns.size() - 1;
        continue;
      }
      auto first = std::min(TableEffectiveColumnOf(grid, nextColumn), grid.ColumnCount);
      nextColumn += entry.Span;
      auto end = std::min(TableEffectiveColumnOf(grid, nextColumn - 1) + 1, grid.ColumnCount);
      if (first < end)
      {
        auto left = style.GetWritingMode().IsBidiLTR() ? columnPositions[first]
                                                       : columnPositions.back() - columnPositions[end];
        column.Rect =
          LayoutRect(border.Left + padding.Left + left + spacing.Width(), contentTop + spacing.Height(),
                     columnPositions[end] - columnPositions[first] - spacing.Width(),
                     std::max(0_lu, rowGroupTop - contentTop - spacing.Height() * 2));
      }
      if (entry.Group)
      {
        column.Group = columnGroup;
        fragment.EnsureRareData().TableColumns[*columnGroup].Rect.Unite(column.Rect);
      }
    }

    if (collapsed)
    {
      // The table paints each distinct border, from the one with the lowest precedence to the highest,
      // along the cells that have it, from the last row group's bottom right cell to the first's top
      // left.
      List<CollapsedBorder> distinctBorders;
      for (const auto &groupBorders : collapsed->Cells)
      {
        for (const auto &cellBorders : groupBorders)
        {
          for (const auto *side :
               {&cellBorders.Left, &cellBorders.Right, &cellBorders.Top, &cellBorders.Bottom})
          {
            if (side->Exists()
                && std::ranges::none_of(distinctBorders, [&](const CollapsedBorder &other)
                                        { return other.IsSameIgnoringColor(*side); }))
            {
              distinctBorders.push_back(*side);
            }
          }
        }
      }
      std::ranges::sort(distinctBorders, CollapsedBorderLoses);
      for (const auto &distinctBorder : distinctBorders)
      {
        for (auto group = grid.RowGroups.size(); group-- > 0;)
        {
          const auto &rowGroup = grid.RowGroups[group];
          for (auto row = rowGroup.Rows.size(); row-- > 0;)
          {
            for (auto column = grid.ColumnCount; column-- > 0;)
            {
              auto index = rowGroup.Slots[row][column];
              // An invisible cell paints none of its collapsed borders.
              if (!index || rowGroup.Cells[*index].Row != row || rowGroup.Cells[*index].Column != column
                  || css::used::Visibility(rowGroup.Cells[*index].Box->Style())
                       != css::computed::Visibility::Visible)
              {
                continue;
              }
              AddCollapsedBorderLines(fragment.EnsureRareData().CollapsedBorders,
                                      collapsed->Cells[group][*index], cellRects[group][*index],
                                      distinctBorder, style.GetWritingMode(), style.DeviceScaleFactor());
            }
          }
        }
      }
    }

    if (columns)
    {
      if (ClonesDecorations(table) && columns->Flow.CloneCount())
      {
        columns->Flow.EndClones(columns->Flow.CloneCount() - 1);
      }
      rowGroupTop = columns->Flow.Place(columnFlowTop + rowGroupTop, border.Bottom + padding.Bottom,
                                        BreakAppeal::LastResort)
                    - columnFlowTop;
    }
    auto height = rowGroupTop - contentTop;
    geometry.SetContentBoxHeight(height);
    auto tableBoxHeight = height + edges.VerticalBorderAndPadding();
    tableHeight = tableBoxTop + tableBoxHeight;
    if (auto breakAfter = columns ? _breaksAfterRows.find(&table) : _breaksAfterRows.end();
        breakAfter != _breaksAfterRows.end() && breakAfter->second == ColumnBreak::Force
        && !EndTablePart(table, true))
    {
      // The columns break between it and the caption below it.
      auto forcedTop = columns->Flow.ForceBreak(columnFlowTop + tableHeight);
      tableHeight = forcedTop ? *forcedTop - columnFlowTop : tableHeight;
    }
    layoutCaptions(css::computed::CaptionSide::Bottom);
    fragment.BorderBoxRect = LayoutRect(contentLeft + margin.Left, top, width, tableHeight);
    if (!grid.Captions.empty())
    {
      fragment.EnsureRareData().DecorationRect = LayoutRect(0_lu, tableBoxTop, width, tableBoxHeight);
      if (table.IsInlineTableBox())
      {
        // They take room on its line too.
        geometry.SetContentBoxHeight(tableHeight - edges.VerticalBorderAndPadding());
      }
    }
    fragment.ContentBoxRect = LayoutRect(border.Left + padding.Left, contentTop, contentWidth, height);
    if (table.IsContainingBlockForOutOfFlowPosition())
    {
      // Its captions are in it too, but not in its borders, as in Chrome.
      PlaceOutOfFlowBoxes(table, fragment,
                          LayoutRect(border.Left, border.Top, width - border.Left - border.Right,
                                     tableHeight - border.Top - border.Bottom));
    }
    fragment.ScrollableOverflow = TablePartOverflow(fragment);
    auto topMargins = AdjoiningMargins {};
    topMargins.Add(margin.Top);
    auto bottomMargins = AdjoiningMargins {};
    bottomMargins.Add(margin.Bottom);
    // An inline-block it's in takes no baseline from it, as the render tree has it.
    auto laidOut = LaidOutBlockBox {krys::move(fragment), margin, topMargins, bottomMargins, false, null};
    if (!table.IsLayoutContainmentBox())
    {
      laidOut.FirstBaseline = tableBaseline;
      laidOut.LastBaseline = lastTableBaseline;
    }
    return laidOut;
  }

  LayoutUnit BoxLayout::TableCellHeight(const ElementBox &cell, const LaidOutBlockBox &laidOut,
                                        const BlockLayoutBoxEdges &edges) const noexcept
  {
    const auto height = laidOut.Fragment.BorderBoxRect.Height();
    const auto fixed = BlockLayoutFlowHeight(cell).TryFixed();
    if (!fixed || !fixed->IsPositive())
    {
      return height;
    }
    // In quirks mode, it includes its borders and padding.
    // @see https://quirks.spec.whatwg.org/#the-table-cell-height-box-sizing-quirk
    auto specified = css::ToUsed<LayoutUnit>(*fixed, cell.Style().UsedZoomForLength());
    if (cell.Style().BoxSizing() != css::computed::BoxSizing::BorderBox
        && !_tree.GetDocument().InQuirksMode())
    {
      specified += edges.VerticalBorderAndPadding();
    }
    return std::max(height, specified);
  }

  void BoxLayout::AddTableCellToRow(TableRowSize &row, const ElementBox &cell, const LaidOutBlockBox &laidOut,
                                    const BlockLayoutBoxEdges &edges, bool spansRows) const noexcept
  {
    if (!spansRows)
    {
      row.Height = std::max(row.Height, TableCellHeight(cell, laidOut, edges));
    }
    if (!TableCellIsBaselineAligned(cell))
    {
      return;
    }
    // The baseline is the first row's.
    const auto baseline = TableCellBaseline(laidOut, edges);
    if (baseline <= edges.Border.Top + edges.Padding.Top)
    {
      return;
    }
    row.Baseline = std::max(row.Baseline, baseline);
    // A cell moved down to the row's baseline goes into the room its own height leaves it, as in Chrome: only
    // its content below its baseline makes the row higher. A spanning cell's doesn't count in its first row.
    if (!spansRows)
    {
      row.Descent = std::max(row.Descent, laidOut.Fragment.BorderBoxRect.Height() - baseline);
    }
    row.Height = std::max(row.Height, row.Baseline + row.Descent);
  }

  BoxFragment BoxLayout::StartTableRow(const ElementBox &row, const LayoutRect &rect,
                                       LayoutUnit spacing) noexcept
  {
    BoxFragment fragment;
    fragment.GeneratingBox = ShareCheckedPtr<const Box>(&row);
    fragment.PaintsOwnBorders = false;
    fragment.PaintsOwnBackground = false;
    fragment.BorderBoxRect = rect;
    fragment.EnsureRareData().CellsBackgroundRect =
      LayoutRect(spacing, 0_lu, rect.Width() - spacing - spacing, rect.Height());
    SetTablePartGeometry(row, rect);
    return fragment;
  }

  void BoxLayout::PlaceTableCell(const ElementBox &cell, BoxFragment &fragment,
                                 const BlockLayoutBoxEdges &edges, const LayoutRect &rect,
                                 LayoutUnit contentOffset, LayoutUnit tableContentWidth,
                                 Maybe<LayoutUnit> offsetsBasis, bool collapsed,
                                 BlockLayoutColumns *columns) noexcept
  {
    const auto isOrthogonal = BlockLayoutIsOrthogonal(cell);
    MoveTableCellContent(fragment, contentOffset);
    if (collapsed && !isOrthogonal)
    {
      fragment.EnsureRareData().CollapsedBorder =
        RectEdges<LayoutUnit> {edges.Border.Top, edges.Border.Right, edges.Border.Bottom, edges.Border.Left};
    }
    fragment.BorderBoxRect = rect;
    auto &geometry = _layoutState->EnsureGeometryForBox(cell);
    geometry.SetTopLeft(rect.Location());
    if (columns && !isOrthogonal)
    {
      // It was laid out with what's above its content in its top border.
      SetBlockLayoutGeometryEdges(geometry, edges);
    }
    fragment.PaintsOwnBorders = !collapsed;
    if (TableCellHidesEmptyCell(cell, collapsed))
    {
      fragment.PaintsOwnBorders = false;
      fragment.PaintsOwnBackground = false;
    }
    // Its content box moves with its content, and it places its absolutely positioned boxes, and overflows,
    // as stretched: an orthogonal cell's along its own axes.
    fragment.ContentBoxRect.Move(0_lu, contentOffset);
    auto ownEdges = edges;
    if (isOrthogonal)
    {
      auto flowWritingMode = BlockLayoutFlowWritingMode(cell);
      auto writingMode = cell.Style().GetWritingMode();
      ownEdges.Border = BlockLayoutEdgesInFlow(ownEdges.Border, flowWritingMode, writingMode);
      ownEdges.Padding = BlockLayoutEdgesInFlow(ownEdges.Padding, flowWritingMode, writingMode);
    }
    ownEdges.Scrollbar = ScrollbarSpace(cell);
    const auto ownSize = isOrthogonal ? rect.Size().TransposedSize() : rect.Size();
    if (cell.IsContainingBlockForOutOfFlowPosition())
    {
      RestoreStaticPositionsInCell(cell, fragment, contentOffset);
      const auto &border = ownEdges.Border;
      const auto &scrollbar = ownEdges.Scrollbar;
      if (columns)
      {
        columns->ParallelBoxes.push_back(&cell);
      }
      PlaceOutOfFlowBoxes(
        cell, fragment,
        LayoutRect(border.Left + scrollbar.Left, border.Top + scrollbar.Top,
                   ownSize.Width() - border.Left - border.Right - scrollbar.Left - scrollbar.Right,
                   ownSize.Height() - border.Top - border.Bottom - scrollbar.Top - scrollbar.Bottom));
      if (columns)
      {
        columns->ParallelBoxes.pop_back();
      }
    }
    fragment.ScrollableOverflow = ScrollableOverflowRect(
      cell, fragment, ownSize, ownEdges, fragment.ContentBoxRect.MaxY() + ownEdges.Padding.Bottom);
    fragment.BorderBoxRect.Move(RelativePositionOffset(cell, tableContentWidth, offsetsBasis));
  }

  Maybe<BoxLayout::TableRowAsks> BoxLayout::AskedByCells(const ElementBox &row) noexcept
  {
    auto asked = TableRowAsks {};
    for (const auto *child = row.FirstChild(); child; child = child->NextSibling())
    {
      const auto *cell = DynamicDowncast<ElementBox>(*child);
      if (!cell || !cell->IsTableCell() || cell->IsPositioned() || !cell->FirstChild())
      {
        return null;
      }
      const auto *cached = cell->ExistingCachedLayout();
      asked.push_back(cached ? cached->AskedCellWidths : null);
    }
    return asked;
  }

  Maybe<BoxFragment> BoxLayout::LayOutTableRowAlone(const ElementBox &row, const CachedBlock &last,
                                                    const TableRowAsks &lastAsked,
                                                    const BoxFragment &lastFragment,
                                                    LayoutSize viewportSize) noexcept
  {
    const auto contentWidth = last.ContainingBlockWidth;
    const auto &table = row.Parent().Parent();
    const auto visibility = css::computed::Visibility::Collapse;
    if (row.IsPositioned() || row.IsContainingBlockForOutOfFlowPosition()
        || row.Style().Visibility() == visibility || row.Parent().Style().Visibility() == visibility)
    {
      return null;
    }
    EnterAlone(row, contentWidth, viewportSize);
    List<const ElementBox *> boxes;
    List<LaidOutBlockBox> cells;
    List<BlockLayoutBoxEdges> edges;
    if (lastAsked.size() != lastFragment.Children.size())
    {
      return null;
    }
    for (const auto *child = row.FirstChild(); child; child = child->NextSibling())
    {
      const auto *cell = DynamicDowncast<ElementBox>(*child);
      const auto index = boxes.size();
      if (!cell || !cell->IsTableCell() || cell->IsPositioned() || index == lastAsked.size()
          || !CachesLayout(*cell) || !cell->FirstChild()
          || TableCellSpans(_tree, *cell) != Pair<size_t, size_t> {last.Row->Row.ColumnSpans[index], 1})
      {
        return null;
      }
      // Its table's columns are as wide as they were if it asks the same of them, or they don't ask it.
      if (!css::computed::IsFixedTableLayout(table.Style()))
      {
        auto askedEdges = TableCellBoxEdges(*cell, 0_lu, null, 0, 0);
        askedEdges.Scrollbar = ScrollbarSpace(*cell);
        const auto asked = AskedTableCellWidths(
          *cell, askedEdges,
          TableCellSpecifiedWidth({}, {.Box = cell}, askedEdges.HorizontalBorderAndPadding()));
        if (!lastAsked[index] || *lastAsked[index] != asked)
        {
          return null;
        }
        cell->EnsureCachedLayout().AskedCellWidths = asked;
      }
      const auto width = lastFragment.Children[index].BorderBoxRect.Width();
      const auto &cellEdges = edges.emplace_back(TableCellBoxEdges(*cell, contentWidth, null, 0, 0));
      auto floats = CreateBlockLayoutFloats(*cell);
      cells.push_back(
        LayoutBlockBox(*cell,
                       {.ContainingBlockWidth = contentWidth,
                        .ContentWidth = std::max(0_lu, width - cellEdges.HorizontalBorderAndPadding()),
                        .Borders = cellEdges.Border},
                       floats));
      cells.back().Fragment.BorderBoxRect.SetWidth(width);
      boxes.push_back(cell);
    }
    if (boxes.size() != lastAsked.size() || boxes.empty())
    {
      return null;
    }
    const auto specified = TableRowSpecifiedHeight(row, boxes);
    auto size = TableRowSize {
      .Height = std::max(LayoutUnit(specified.Percent ? 0.f : specified.Fixed.value_or(0.f)), 0_lu)};
    for (size_t index = 0; index < boxes.size(); ++index)
    {
      AddTableCellToRow(size, *boxes[index], cells[index], edges[index], false);
    }
    auto fragment = StartTableRow(
      row, LayoutRect(lastFragment.BorderBoxRect.Location(), LayoutSize(contentWidth, size.Height)),
      last.Row->Row.Spacing);
    for (size_t index = 0; index < boxes.size(); ++index)
    {
      const auto &cell = *boxes[index];
      auto &laidOut = cells[index];
      if (TableCellResolvesPercentageHeights(cell, laidOut, size.Height))
      {
        return null;
      }
      const auto &place = lastFragment.Children[index].BorderBoxRect;
      PlaceTableCell(cell, laidOut.Fragment, edges[index],
                     LayoutRect(place.X(), 0_lu, place.Width(), size.Height),
                     TableCellContentOffset(cell, laidOut, edges[index], size.Height, size.Baseline),
                     contentWidth, null, false, nullptr);
      fragment.Children.push_back(krys::move(laidOut.Fragment));
    }
    fragment.ScrollableOverflow = TablePartOverflow(fragment);
    auto &cached = row.EnsureCachedLayout().ThisBlock.emplace();
    cached.ContainingBlockWidth = contentWidth;
    cached.Size = fragment.BorderBoxRect.Size();
    auto cachedRow = last.Row->Row;
    cachedRow.Baseline = size.Baseline;
    cached.Row = SharedTableRow::Create(krys::move(cachedRow));
    RecordMargins(fragment);
    ConvertBlockLayoutFragmentToPhysical(fragment, table.Style().GetWritingMode());
    return fragment;
  }

  void BoxLayout::SetTablePartGeometry(const ElementBox &box, const LayoutRect &rect) noexcept
  {
    auto &geometry = _layoutState->EnsureGeometryForBox(box);
    SetBlockLayoutGeometryEdges(geometry, {});
    geometry.SetContentBoxWidth(rect.Width());
    geometry.SetContentBoxHeight(rect.Height());
    geometry.SetTopLeft(rect.Location());
  }

  bool BoxLayout::IsFormControlBox(const Box &box) const noexcept
  {
    const auto *element = _tree.GeneratingElement(box);
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    return htmlElement && Is<HTMLFormControlElement>(*htmlElement) && !Is<HTMLFieldSetElement>(*htmlElement);
  }

  bool BoxLayout::LeavesTableRowUnsized(const ElementBox &box) const noexcept
  {
    const auto &style = box.Style();
    auto overflow = BlockLayoutBlockOverflow(style);
    if (!style.LogicalHeight().IsPercentOrCalculated()
        || (overflow != css::computed::Overflow::Scroll && overflow != css::computed::Overflow::Auto)
        || box.IsInitialContainingBlock() || !box.Parent().IsTableCell() || !box.IsBlockLevelBox()
        || !box.IsInFlow() || box.IsReplacedBox() || IsFormControlBox(box))
    {
      return false;
    }
    const auto &cell = box.Parent();
    const auto &table = cell.Parent().Parent().Parent();
    return cell.Style().LogicalHeight().TryFixed() || TableSpecifiesHeight(table);
  }

  bool BoxLayout::TableSpecifiesHeight(const ElementBox &table) noexcept
  {
    const auto &height = table.Style().LogicalHeight();
    return !height.IsAuto() && !BlockLayoutIsContentSize(height);
  }

  bool BoxLayout::TableCellResolvesPercentageHeights(const ElementBox &cell, const LaidOutBlockBox &laidOut,
                                                     LayoutUnit height) noexcept
  {
    const auto &table = cell.Parent().Parent().Parent();
    if (!cell.Style().LogicalHeight().TryFixed()
        && (!TableSpecifiesHeight(table) || height <= laidOut.Fragment.BorderBoxRect.Height()))
    {
      return false;
    }
    // Those of what's in anonymous blocks and inline boxes, which aren't containing blocks, are of the
    // cell's height too.
    auto hasPercentageHeights = [](this auto &self, const ElementBox &container) -> bool
    {
      for (auto *child = container.FirstChild(); child; child = child->NextSibling())
      {
        const auto *childBox = DynamicDowncast<ElementBox>(*child);
        if (!childBox)
        {
          continue;
        }
        const auto &style = childBox->Style();
        auto isTransparent = childBox->IsInlineBox() || (childBox->IsAnonymous() && childBox->IsBlockBox());
        if (isTransparent ? self(*childBox) : HasHeightOfContainingBlock(style))
        {
          return true;
        }
      }
      return false;
    };
    return hasPercentageHeights(cell);
  }

  bool BoxLayout::ImageCollapsesToEmpty(const ElementBox &box) const noexcept
  {
    const auto *missingImage = _tree.MissingImage(box);
    if (!missingImage || !missingImage->ShowsBrokenImage || !missingImage->AltText.empty()
        || box.Style().Display() != css::computed::Display::Inline)
    {
      return false;
    }
    auto *element = _tree.GeneratingElement(box);
    if (!element || !element->HasAttribute(u8"alt"))
    {
      return false;
    }
    return _tree.GetDocument().InNoQuirksMode()
           || (box.Style().LogicalWidth().IsAuto() && box.Style().LogicalHeight().IsAuto());
  }

  bool BoxLayout::TableCellIsBaselineAligned(const ElementBox &cell) noexcept
  {
    const auto &verticalAlign = cell.Style().VerticalAlign();
    return !verticalAlign.IsTop() && !verticalAlign.IsMiddle() && !verticalAlign.IsBottom()
           && !verticalAlign.IsWebkitBaselineMiddle();
  }

  LayoutUnit BoxLayout::TableCellBaseline(const LaidOutBlockBox &cell,
                                          const BlockLayoutBoxEdges &edges) noexcept
  {
    return cell.FirstBaseline.value_or(cell.Fragment.BorderBoxRect.Height() - edges.Border.Bottom
                                       - edges.Padding.Bottom);
  }

  LayoutUnit BoxLayout::TableCellContentOffset(const ElementBox &cell, const LaidOutBlockBox &laidOut,
                                               const BlockLayoutBoxEdges &edges, LayoutUnit rowHeight,
                                               LayoutUnit rowBaseline) noexcept
  {
    const auto &verticalAlign = cell.Style().VerticalAlign();
    auto height = laidOut.Fragment.BorderBoxRect.Height();
    if (verticalAlign.IsMiddle())
    {
      return (rowHeight - height) / 2;
    }
    if (verticalAlign.IsBottom())
    {
      return rowHeight - height;
    }
    if (!TableCellIsBaselineAligned(cell))
    {
      return 0_lu;
    }
    auto baseline = TableCellBaseline(laidOut, edges);
    auto borderAndPaddingTop = edges.Border.Top + edges.Padding.Top;
    // One with no lines or blocks has nothing to align, and the static positions in it stay at its top.
    if (baseline == borderAndPaddingTop
        && (!cell.FirstInFlowChild() || (HasInlineContent(cell) && !laidOut.FirstBaseline)))
    {
      return 0_lu;
    }
    return baseline > borderAndPaddingTop || !height ? rowBaseline - baseline : 0_lu;
  }
}
