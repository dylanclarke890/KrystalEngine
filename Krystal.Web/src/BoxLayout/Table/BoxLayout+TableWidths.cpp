#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout-Inlines.hpp"
#include "Krystal.Web/BoxLayout/BoxLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxInlines.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Backgrounds/Computed/BackgroundsQueries.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOutputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"

#include <algorithm>
#include <ranges>

namespace krys::web::layout
{
  bool BoxLayout::IsNowrapCellInQuirksMode(const ElementBox &cell) const noexcept
  {
    const auto *element = _tree.GetDocument().InQuirksMode() ? _tree.GeneratingElement(cell) : nullptr;
    const auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    return htmlElement && Is<HTMLTableCellElement>(*htmlElement) && element->HasAttribute(u8"nowrap");
  }

  CachedLayout::CellWidths BoxLayout::AskedTableCellWidths(const ElementBox &cell,
                                                           const BlockLayoutBoxEdges &edges,
                                                           const TableCellWidth &specified) noexcept
  {
    const auto &style = cell.Style();
    auto content = ContentIntrinsicWidths(cell);
    const auto borderAndPadding = edges.HorizontalBorderAndPadding();
    const auto &ownWidth = BlockLayoutFlowWidth(cell);
    // A fixed width is a cell's maximum, if not less than its minimum, as the render tree has it.
    if (specified.Type == TableColumnWidthType::Fixed && specified.Value > 0)
    {
      auto contentWidth = LayoutUnit(specified.Value);
      if (style.BoxSizing() == css::computed::BoxSizing::BorderBox)
      {
        contentWidth = std::max(0_lu, contentWidth - borderAndPadding);
      }
      if (!ownWidth.IsAuto() && IsNowrapCellInQuirksMode(cell))
      {
        content.Minimum = std::max(content.Minimum, contentWidth);
      }
      content.Maximum = std::max(content.Minimum, contentWidth);
    }
    else if (ownWidth.IsMinContent())
    {
      content.Maximum = content.Minimum;
    }
    else if (ownWidth.IsMaxContent())
    {
      content.Minimum = content.Maximum;
    }
    // Its maximum width limits its minimum too, as in other browsers, so that a cell can be narrower than its
    // content.
    content = LimitIntrinsicWidths(
      cell, content, BlockLayoutFlowMinWidth(cell), BlockLayoutFlowMaxWidth(cell),
      [&](const auto &size, Maybe<LayoutUnit> basis)
      {
        return BlockLayoutSizeLessScrollbars(size, basis, borderAndPadding,
                                             edges.Scrollbar.Left + edges.Scrollbar.Right, style);
      });
    return {content, borderAndPadding, specified};
  }

  TableWidths BoxLayout::TableIntrinsicWidths(const ElementBox &table, const TableGrid &grid) noexcept
  {
    const auto &style = table.Style();
    if (css::computed::IsFixedTableLayout(style))
    {
      return FixedTableIntrinsicWidths(table, grid);
    }
    auto widths = TableWidths {};
    widths.Columns.resize(grid.ColumnCount);
    auto spacing = TableBorderSpacing(style).Width();

    struct SpanningCell
    {
      const TableGridCell *Cell;
      float Minimum;
      float Maximum;
      TableCellWidth Width;
    };

    List<SpanningCell> spanningCells;
    auto collapsed = ResolveTableCollapsedBorders(table, grid);

    // A column or column group with no columns asks for its width, or its column group's, and its minimum
    // width, for each column it spans. Those no cell ends between share an effective column, which asks
    // for theirs together.
    struct EffectiveColumnWidth
    {
      float Minimum {0};
      float Fixed {0};
      float Percent {0};
      size_t FixedCount {0};
      size_t PercentCount {0};
    };

    List<EffectiveColumnWidth> columnWidths(grid.ColumnCount);
    const Box *columnGroup = nullptr;
    size_t realColumn = 0;
    for (const auto &entry : grid.Columns)
    {
      if (entry.IsGroupWithColumns)
      {
        columnGroup = entry.Box;
        continue;
      }
      auto columnWidth = TableWidthOf(*entry.Box);
      if (columnWidth.IsCalculated || columnWidth.Type == TableColumnWidthType::Auto)
      {
        columnWidth = columnGroup ? TableWidthOf(*columnGroup) : TableCellWidth {};
      }
      auto minimum =
        BlockLayoutContentSize(BlockLayoutFlowMinWidth(*entry.Box), null, 0_lu, entry.Box->Style())
          .value_or(0_lu)
          .ToFloat();
      for (auto end = realColumn + entry.Span; realColumn < end; ++realColumn)
      {
        auto effectiveColumn = TableEffectiveColumnOf(grid, realColumn);
        if (effectiveColumn >= grid.ColumnCount)
        {
          continue;
        }
        auto &asked = columnWidths[effectiveColumn];
        asked.Minimum += minimum;
        if (columnWidth.Type == TableColumnWidthType::Fixed)
        {
          asked.Fixed += columnWidth.Value;
          ++asked.FixedCount;
        }
        else if (columnWidth.Type == TableColumnWidthType::Percent)
        {
          asked.Percent += columnWidth.Value;
          ++asked.PercentCount;
        }
      }
      // The last column in a column group ends it.
      if (!entry.IsGroup && !entry.HasNextSibling)
      {
        columnGroup = nullptr;
      }
    }
    for (size_t index = 0; index < grid.ColumnCount; ++index)
    {
      const auto &asked = columnWidths[index];
      auto &column = widths.Columns[index];
      auto span = TableEffectiveColumnSpan(grid, index);
      column.CellMinimum = asked.Minimum;
      // Auto columns among them can still grow.
      column.CellMaximum = asked.Fixed;
      if (asked.FixedCount == span && asked.Fixed > 0)
      {
        column.CellType = TableColumnWidthType::Fixed;
        column.CellWidth = asked.Fixed;
      }
      else if (asked.PercentCount == span && asked.Percent > 0)
      {
        widths.HasPercent = true;
        column.CellType = TableColumnWidthType::Percent;
        column.CellWidth = asked.Percent;
      }
    }

    // With no columns' widths to take or borders to share, what a cell asks for is up to it alone.
    const auto cellsAskAlone = !collapsed && grid.Columns.empty() && style.GetWritingMode().IsHorizontal()
                               && !_tree.GetDocument().InQuirksMode();
    for (size_t group = 0; group < grid.RowGroups.size(); ++group)
    {
      const auto &rowGroup = grid.RowGroups[group];
      for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
      {
        const auto &cell = rowGroup.Cells[index];
        const auto &cellStyle = cell.Box->Style();
        auto &column = widths.Columns[cell.Column];
        auto content = IntrinsicWidths {};
        auto borderAndPadding = 0_lu;
        auto width = TableCellWidth {};
        const auto *cached =
          cellsAskAlone && cell.Box->FirstChild() ? cell.Box->ExistingCachedLayout() : nullptr;
        if (cached && cached->AskedCellWidths)
        {
          column.EmptyCellsOnly = false;
          content = cached->AskedCellWidths->Content;
          borderAndPadding = cached->AskedCellWidths->BorderAndPadding;
          width = cached->AskedCellWidths->Specified;
        }
        else
        {
          auto edges = TableCellBoxEdges(*cell.Box, 0_lu, collapsed, group, index);
          // A cell's scrollbars widen its column, as the render tree has it, rather than take room from a
          // width it's given.
          edges.Scrollbar = ScrollbarSpace(*cell.Box);
          const auto &cellPadding = edges.Padding;
          auto hasPadding = cellPadding.Top || cellPadding.Right || cellPadding.Bottom || cellPadding.Left;
          if (cell.Box->FirstChild() || css::computed::HasBorder(cellStyle) || hasPadding
              || css::computed::HasBackground(cellStyle))
          {
            column.EmptyCellsOnly = false;
          }
          const auto asked = AskedTableCellWidths(
            *cell.Box, edges, TableCellSpecifiedWidth(grid, cell, edges.HorizontalBorderAndPadding()));
          content = asked.Content;
          borderAndPadding = asked.BorderAndPadding;
          width = asked.Specified;
          if (cellsAskAlone && cell.Box->FirstChild() && CachesLayout(*cell.Box))
          {
            cell.Box->EnsureCachedLayout().AskedCellWidths = asked;
          }
        }
        if (cell.ColSpanAttribute != 1)
        {
          // Spanning cells get their share once the others have theirs, but a cell starting in a column
          // makes it at least 1px wide if it has any width.
          auto maximum = (content.Maximum + borderAndPadding).ToFloat();
          column.CellMinimum = std::max(column.CellMinimum, maximum ? 1.f : 0.f);
          spanningCells.push_back({&cell, (content.Minimum + borderAndPadding).ToFloat(), maximum, width});
          continue;
        }
        column.CellMinimum = std::max(column.CellMinimum, (content.Minimum + borderAndPadding).CeilToFloat());
        column.CellMaximum = std::max(column.CellMaximum, (content.Maximum + borderAndPadding).CeilToFloat());

        if (width.Type == TableColumnWidthType::Fixed && width.Value > 0)
        {
          // Its border box width, which a fixed width larger than the others' sets.
          auto borderBoxWidth = width.Value;
          if (cellStyle.BoxSizing() != css::computed::BoxSizing::BorderBox)
          {
            borderBoxWidth += borderAndPadding.ToFloat();
          }
          // A percentage from another cell wins.
          if (column.CellType == TableColumnWidthType::Auto
              || (column.CellType == TableColumnWidthType::Fixed && borderBoxWidth > column.CellWidth))
          {
            column.CellType = TableColumnWidthType::Fixed;
            column.CellWidth = borderBoxWidth;
          }
        }
        else if (width.Type == TableColumnWidthType::Percent)
        {
          widths.HasPercent = true;
          if (width.Value > 0
              && (column.CellType != TableColumnWidthType::Percent || width.Value > column.CellWidth))
          {
            column.CellType = TableColumnWidthType::Percent;
            column.CellWidth = width.Value;
          }
        }
        else if (width.IsCalculated)
        {
          column.CellType = TableColumnWidthType::Auto;
        }
      }
    }
    for (auto &column : widths.Columns)
    {
      column.CellMaximum = std::max(column.CellMaximum, column.CellMinimum);
      column.Minimum = column.CellMinimum;
      column.Maximum = column.CellMaximum;
      column.Type = column.CellType;
      column.Width = column.CellWidth;
    }

    // Spanning cells by column, then the fewest columns first; of those spanning as many, the last first.
    std::ranges::stable_sort(spanningCells, {}, [](const SpanningCell &cell) { return cell.Cell->Column; });
    List<SpanningCell> orderedSpanningCells;
    for (const auto &cell : spanningCells)
    {
      auto position =
        std::ranges::find_if(orderedSpanningCells, [&](const SpanningCell &other)
                             { return cell.Cell->ColSpanAttribute <= other.Cell->ColSpanAttribute; });
      orderedSpanningCells.insert(position, cell);
    }
    auto spanningMaximum = 0.f;
    for (const auto &cell : orderedSpanningCells)
    {
      spanningMaximum =
        std::max(spanningMaximum, AddSpanningTableCellWidths(widths.Columns, *cell.Cell, cell.Width,
                                                             cell.Minimum, cell.Maximum, spacing.ToFloat()));
    }

    // The table's widths add up its columns'. Percentage columns would make it wide enough for each to
    // have its share, and the others the rest.
    auto minimum = 0_lu;
    auto maximum = 0_lu;
    auto maximumForPercent = 0.f;
    auto maximumForNonPercent = 0.f;
    auto remainingPercent = 100.f;
    constexpr auto tableMaximumWidth = 1'000'000.f;
    for (auto &column : widths.Columns)
    {
      minimum += LayoutUnit(column.Minimum);
      maximum += LayoutUnit(column.Maximum);
      if (column.Type == TableColumnWidthType::Percent)
      {
        auto percent = std::min(column.Width, remainingPercent);
        maximumForPercent =
          std::max(maximumForPercent, percent > 0 ? column.Maximum * 100 / percent : tableMaximumWidth);
        remainingPercent -= percent;
      }
      else
      {
        maximumForNonPercent += column.Maximum;
      }
    }
    if (maximumForNonPercent > 0)
    {
      maximumForNonPercent =
        remainingPercent > 0 ? maximumForNonPercent * 100 / remainingPercent : tableMaximumWidth;
    }
    widths.ScaledWidth =
      std::min(LayoutUnit(tableMaximumWidth), LayoutUnit(std::max(maximumForPercent, maximumForNonPercent)));
    // A table in a cell isn't scaled: the outer table's columns are; nor in a flex or grid container, as
    // the render tree has it.
    auto isInTableCell = false;
    for (const auto *ancestor = &table; !ancestor->IsInitialContainingBlock(); ancestor = &ancestor->Parent())
    {
      if (ancestor != &table
          && (ancestor->IsTableCell() || ancestor->IsFlexBox() || ancestor->IsGridFormattingContext()))
      {
        isInTableCell = true;
        break;
      }
    }
    if (!isInTableCell)
    {
      maximum = std::max(maximum, widths.ScaledWidth);
    }
    maximum = std::max(maximum, LayoutUnit(std::min(spanningMaximum, tableMaximumWidth)));

    auto edges = UsedTableBoxEdges(table, grid, 0_lu, collapsed);
    widths.BordersPaddingAndSpacing =
      edges.HorizontalBorderAndPadding()
      + (grid.ColumnCount ? spacing * static_cast<int32>(grid.ColumnCount + 1) : 0_lu);
    minimum += widths.BordersPaddingAndSpacing;
    maximum += widths.BordersPaddingAndSpacing;

    // A caption's minimum, with its fixed margins, is the table's least.
    for (const auto *caption : grid.Captions)
    {
      minimum = std::max(minimum, TableCaptionMinimumWidth(*caption));
    }
    widths.Widths = {minimum, std::max(maximum, minimum)};
    return widths;
  }

  TableWidths BoxLayout::FixedTableIntrinsicWidths(const ElementBox &table, const TableGrid &grid) noexcept
  {
    const auto &style = table.Style();
    auto widths = TableWidths {};
    widths.Columns.resize(grid.ColumnCount);
    auto collapsed = ResolveTableCollapsedBorders(table, grid);
    auto usedWidth = 0.f;

    // A column's fixed width or percentage, times the columns of each effective column it spans.
    size_t effectiveColumn = 0;
    for (const auto &entry : grid.Columns)
    {
      if (entry.IsGroupWithColumns)
      {
        continue;
      }
      auto columnWidth = TableWidthOf(*entry.Box);
      for (size_t span = entry.Span; span && effectiveColumn < grid.ColumnCount; ++effectiveColumn)
      {
        auto spanInColumn = TableEffectiveColumnSpan(grid, effectiveColumn);
        auto &column = widths.Columns[effectiveColumn];
        if (columnWidth.Value > 0 && columnWidth.Type != TableColumnWidthType::Auto)
        {
          column.Type = columnWidth.Type;
          column.Width = columnWidth.Value * static_cast<float>(spanInColumn);
          if (columnWidth.Type == TableColumnWidthType::Fixed)
          {
            usedWidth += column.Width;
          }
        }
        span -= std::min(span, spanInColumn);
      }
    }

    // The first row's cells give the columns no column gave a width, shared by the columns they span.
    auto first =
      std::ranges::find_if(grid.RowGroups, [](const auto &rowGroup) { return !rowGroup.Rows.empty(); });
    if (first != grid.RowGroups.end())
    {
      auto group = static_cast<size_t>(first - grid.RowGroups.begin());
      size_t column = 0;
      for (size_t index = 0; index < first->Cells.size() && first->Cells[index].Row == 0; ++index)
      {
        const auto &cell = first->Cells[index];
        auto edges = TableCellBoxEdges(*cell.Box, 0_lu, collapsed, group, index);
        // A cell's scrollbars widen its column, as the render tree has it, rather than take room from a
        // width it's given.
        edges.Scrollbar = ScrollbarSpace(*cell.Box);
        auto borderAndPadding = edges.HorizontalBorderAndPadding();
        auto width = TableCellSpecifiedWidth(grid, cell, borderAndPadding);
        auto borderBoxWidth = 0.f;
        if (width.Type == TableColumnWidthType::Fixed && width.Value > 0)
        {
          borderBoxWidth =
            cell.Box->Style().BoxSizing() == css::computed::BoxSizing::BorderBox
              ? std::max(width.Value,
                         (borderAndPadding - edges.Scrollbar.Left - edges.Scrollbar.Right).ToFloat())
              : width.Value + borderAndPadding.ToFloat();
          width.Value = borderBoxWidth;
        }
        else if (width.IsCalculated)
        {
          width = {};
        }
        auto span = static_cast<float>(cell.ColSpanAttribute);
        for (size_t usedSpan = 0; usedSpan < cell.ColSpanAttribute && column < grid.ColumnCount; ++column)
        {
          auto columnSpan = TableEffectiveColumnSpan(grid, column);
          auto share = static_cast<float>(columnSpan) / span;
          if (widths.Columns[column].Type == TableColumnWidthType::Auto
              && width.Type != TableColumnWidthType::Auto)
          {
            widths.Columns[column].Type = width.Type;
            widths.Columns[column].Width = width.Value * share;
            usedWidth += borderBoxWidth * share;
          }
          usedSpan += columnSpan;
        }
      }
    }

    // The table is as wide as its columns; one with a percentage width can be as wide as anything, so
    // that tables around it can fill what they're in.
    auto edges = UsedTableBoxEdges(table, grid, 0_lu, collapsed);
    auto spacing = TableBorderSpacing(style).Width();
    widths.BordersPaddingAndSpacing =
      edges.HorizontalBorderAndPadding()
      + (grid.ColumnCount ? spacing * static_cast<int32>(grid.ColumnCount + 1) : 0_lu);
    auto minimum = LayoutUnit(usedWidth) + widths.BordersPaddingAndSpacing;
    auto maximum = minimum;
    constexpr auto tableMaximumWidth = LayoutUnit(1'000'000);
    if ((style.LogicalWidth().TryPercentage() || style.LogicalWidth().IsCalculated())
        && maximum < tableMaximumWidth)
    {
      maximum = tableMaximumWidth;
    }
    for (const auto *caption : grid.Captions)
    {
      minimum = std::max(minimum, TableCaptionMinimumWidth(*caption));
    }
    widths.Widths = {minimum, std::max(maximum, minimum)};
    return widths;
  }

  IntrinsicWidths BoxLayout::TableBorderBoxIntrinsicWidths(const ElementBox &table) noexcept
  {
    const auto &style = table.Style();
    auto grid = BuildTableGrid(_tree, table);
    auto content = TableIntrinsicWidths(table, grid).Widths;
    auto borderAndPadding = UsedTableBoxEdges(table, grid, 0_lu, ResolveTableCollapsedBorders(table, grid))
                              .HorizontalBorderAndPadding();
    auto limited = [&](LayoutUnit width, LayoutUnit available)
    {
      auto widthFromStyle = [&](const auto &size)
      {
        // Percentages and `stretch` have nothing to resolve against.
        return size.IsPercentOrCalculated() || size.IsFillAvailable() ? null
               : size.TryFixed() ? TableSpecifiedWidth(table, size, 0_lu, borderAndPadding)
                                 : TableKeywordWidth(size, content, available);
      };
      width = widthFromStyle(style.LogicalWidth()).value_or(width);
      width = BlockLayoutClamp(width, content.Minimum, widthFromStyle(style.LogicalMaxWidth()));
      return BlockLayoutClamp(width, widthFromStyle(style.LogicalMinWidth()), null);
    };
    return {limited(content.Minimum, 0_lu), limited(content.Maximum, LayoutUnit::Max())};
  }

  LayoutUnit BoxLayout::TableCaptionMinimumWidth(const ElementBox &caption) noexcept
  {
    const auto &captionStyle = caption.Style();
    auto captionMinimum = BorderBoxIntrinsicWidths(caption).Minimum;
    for (const auto *captionMargin : {&BlockLayoutMargin(caption, LogicalBoxSide::LogicalLeft),
                                      &BlockLayoutMargin(caption, LogicalBoxSide::LogicalRight)})
    {
      if (auto fixed = captionMargin->TryFixed())
      {
        captionMinimum += css::ToUsed<LayoutUnit>(*fixed, captionStyle.UsedZoomForLength());
      }
    }
    return captionMinimum;
  }

  List<LayoutUnit> BoxLayout::FixedTableColumnPositions(const TableGrid &grid,
                                                        const List<TableColumnLayout> &columns,
                                                        float tableWidth, float spacing) noexcept
  {
    auto count = columns.size();
    List<float> columnWidths(count, 0.f);
    size_t autoCount = 0;
    size_t autoSpan = 0;
    auto totalFixedWidth = 0.f;
    auto totalPercentWidth = 0.f;
    auto totalPercent = 0.f;
    for (size_t index = 0; index < count; ++index)
    {
      switch (columns[index].Type)
      {
        case TableColumnWidthType::Fixed:
          columnWidths[index] = columns[index].Width;
          totalFixedWidth += columnWidths[index];
          break;
        case TableColumnWidthType::Percent:
          columnWidths[index] = columns[index].Width * tableWidth / 100;
          totalPercentWidth += columnWidths[index];
          totalPercent += columns[index].Width;
          break;
        case TableColumnWidthType::Auto:
          ++autoCount;
          autoSpan += TableEffectiveColumnSpan(grid, index);
          break;
      }
    }
    auto totalWidth = totalFixedWidth + totalPercentWidth;
    if (!autoCount || totalWidth > tableWidth)
    {
      if (totalWidth != tableWidth)
      {
        // Fixed widths only grow.
        if (totalFixedWidth && totalWidth < tableWidth)
        {
          totalFixedWidth = 0;
          for (size_t index = 0; index < count; ++index)
          {
            if (columns[index].Type == TableColumnWidthType::Fixed)
            {
              columnWidths[index] = columnWidths[index] * tableWidth / totalWidth;
              totalFixedWidth += columnWidths[index];
            }
          }
        }
        if (totalPercent)
        {
          totalPercentWidth = 0;
          for (size_t index = 0; index < count; ++index)
          {
            if (columns[index].Type == TableColumnWidthType::Percent)
            {
              columnWidths[index] = columns[index].Width * (tableWidth - totalFixedWidth) / totalPercent;
              totalPercentWidth += columnWidths[index];
            }
          }
        }
        totalWidth = totalFixedWidth + totalPercentWidth;
      }
    }
    else
    {
      // The auto columns share what's left, each spanning columns taking the spacing between them; the
      // last gets the remainder.
      auto remainingWidth =
        tableWidth - totalFixedWidth - totalPercentWidth - spacing * static_cast<float>(autoSpan - autoCount);
      size_t lastAuto = 0;
      for (size_t index = 0; index < count; ++index)
      {
        if (columns[index].Type != TableColumnWidthType::Auto)
        {
          continue;
        }
        auto span = TableEffectiveColumnSpan(grid, index);
        auto width = remainingWidth * static_cast<float>(span) / static_cast<float>(autoSpan);
        columnWidths[index] = width + spacing * static_cast<float>(span - 1);
        remainingWidth -= width;
        if (!remainingWidth)
        {
          break;
        }
        lastAuto = index;
        autoSpan -= span;
      }
      if (remainingWidth)
      {
        columnWidths[lastAuto] += remainingWidth;
      }
      totalWidth = tableWidth;
    }
    if (totalWidth < tableWidth)
    {
      // Any extra space is shared by all the columns.
      auto remainingWidth = tableWidth - totalWidth;
      for (auto total = count; total;)
      {
        auto width = remainingWidth / static_cast<float>(total);
        remainingWidth -= width;
        columnWidths[--total] += width;
      }
      if (count)
      {
        columnWidths[count - 1] += remainingWidth;
      }
    }
    List<LayoutUnit> positions;
    auto position = 0.f;
    for (auto columnWidth : columnWidths)
    {
      positions.push_back(LayoutUnit(position));
      position += columnWidth + spacing;
    }
    positions.push_back(LayoutUnit(position));
    return positions;
  }

  float BoxLayout::AddSpanningTableCellWidths(List<TableColumnLayout> &columns, const TableGridCell &cell,
                                              const TableCellWidth &width, float cellMinimum,
                                              float cellMaximum, float spacing) noexcept
  {
    auto cellPercent = Maybe<float> {};
    if (width.Type == TableColumnWidthType::Percent && width.Value > 0)
    {
      cellPercent = width.Value;
    }
    auto cellIsPercentOrCalculated = cellPercent || width.IsCalculated;
    auto first = cell.Column;
    auto last = first;
    // The spacing between the columns is the cell's.
    cellMinimum += spacing;
    cellMaximum += spacing;
    auto totalPercent = 0.f;
    auto spanMinimum = 0.f;
    auto spanMaximum = 0.f;
    auto allColumnsArePercent = true;
    auto allColumnsAreFixed = true;
    auto haveAuto = false;
    auto spanHasEmptyCellsOnly = true;
    auto fixedWidth = 0.f;
    for (; last < columns.size() && last < first + cell.ColumnSpan; ++last)
    {
      auto &column = columns[last];
      switch (column.CellType)
      {
        case TableColumnWidthType::Percent:
          totalPercent += column.CellWidth;
          allColumnsAreFixed = false;
          break;
        case TableColumnWidthType::Fixed:
          fixedWidth += column.CellWidth;
          allColumnsArePercent = false;
          break;
        case TableColumnWidthType::Auto:
          haveAuto = true;
          // A percentage another spanning cell gave it stays.
          if (column.Type == TableColumnWidthType::Percent)
          {
            totalPercent += column.Width;
          }
          else
          {
            column.Type = TableColumnWidthType::Auto;
            allColumnsArePercent = false;
          }
          allColumnsAreFixed = false;
          break;
      }
      if (!column.EmptyCellsOnly)
      {
        spanHasEmptyCellsOnly = false;
      }
      spanMinimum += column.Minimum;
      spanMaximum += column.Maximum;
      cellMinimum -= spacing;
      cellMaximum -= spacing;
    }

    // A percentage the columns' own don't already reach or exceed: the columns without one share what's
    // missing in proportion to their maximums.
    auto tableWidth = 0.f;
    if (cellPercent && (totalPercent > *cellPercent || allColumnsArePercent))
    {
      cellPercent = null;
      cellIsPercentOrCalculated = false;
    }
    if (cellPercent)
    {
      tableWidth = std::max(spanMaximum, cellMaximum) * 100 / *cellPercent;
      auto percentMissing = *cellPercent - totalPercent;
      auto totalWidth = 0.f;
      for (auto index = first; index < last; ++index)
      {
        if (columns[index].Type != TableColumnWidthType::Percent)
        {
          totalWidth += columns[index].Maximum;
        }
      }
      for (auto index = first; index < last; ++index)
      {
        auto &column = columns[index];
        if (column.Type != TableColumnWidthType::Percent)
        {
          auto percent = percentMissing * (totalWidth ? column.Maximum / totalWidth : 1);
          totalWidth -= column.Maximum;
          percentMissing -= percent;
          column.Type = percent > 0 ? TableColumnWidthType::Percent : TableColumnWidthType::Auto;
          column.Width = percent > 0 ? percent : 0;
        }
        if (totalWidth <= 0)
        {
          break;
        }
      }
    }

    // Its minimum, if the columns' don't reach it.
    if (cellMinimum > spanMinimum)
    {
      if (allColumnsAreFixed)
      {
        for (auto index = first; fixedWidth > 0 && index < last; ++index)
        {
          auto &column = columns[index];
          auto minimum = std::max(column.Minimum, cellMinimum * column.CellWidth / fixedWidth);
          fixedWidth -= column.CellWidth;
          cellMinimum -= minimum;
          column.Minimum = minimum;
        }
      }
      else if (allColumnsArePercent)
      {
        // Shared by the percentages.
        auto allocatedMaximum = 0.f;
        for (auto index = first; index < last; ++index)
        {
          auto &column = columns[index];
          auto percent = column.CellType == TableColumnWidthType::Percent ? column.CellWidth : column.Width;
          column.Minimum = std::max(column.Minimum, percent * cellMinimum / totalPercent);
          column.Maximum = percent * cellMaximum / totalPercent;
          allocatedMaximum += column.Maximum;
        }
        cellMaximum -= allocatedMaximum;
      }
      else
      {
        // Fixed columns take their widths first if there are auto ones, then the rest share it in
        // proportion to their maximums.
        auto remainingMaximum = spanMaximum;
        auto remainingMinimum = spanMinimum;
        auto takesFixedWidth = [&](const TableColumnLayout &column)
        {
          return column.CellType == TableColumnWidthType::Fixed && haveAuto && fixedWidth <= cellMinimum;
        };
        for (auto index = first; remainingMaximum >= 0 && index < last; ++index)
        {
          auto &column = columns[index];
          if (takesFixedWidth(column))
          {
            auto minimum = std::max(column.Minimum, column.CellWidth);
            fixedWidth -= column.CellWidth;
            remainingMinimum -= column.Minimum;
            remainingMaximum -= column.Maximum;
            cellMinimum -= minimum;
            column.Minimum = minimum;
          }
        }
        for (auto index = first; remainingMaximum >= 0 && index < last && remainingMinimum < cellMinimum;
             ++index)
        {
          auto &column = columns[index];
          if (!takesFixedWidth(column))
          {
            auto minimum =
              std::max(column.Minimum,
                       remainingMaximum ? cellMinimum * column.Maximum / remainingMaximum : cellMinimum);
            minimum = std::min(column.Minimum + (cellMinimum - remainingMinimum), minimum);
            remainingMaximum -= column.Maximum;
            remainingMinimum -= column.Minimum;
            cellMinimum -= minimum;
            column.Minimum = minimum;
          }
        }
      }
    }

    // Its maximum, unless it asks for a percentage.
    if (!cellIsPercentOrCalculated && cellMaximum > spanMaximum)
    {
      for (auto index = first; spanMaximum >= 0 && index < last; ++index)
      {
        auto &column = columns[index];
        auto maximum =
          std::max(column.Maximum, spanMaximum ? cellMaximum * column.Maximum / spanMaximum : cellMaximum);
        spanMaximum -= column.Maximum;
        cellMaximum -= maximum;
        column.Maximum = maximum;
      }
    }

    // Columns with only empty cells spanned together count as having content.
    if (spanHasEmptyCellsOnly)
    {
      for (auto index = first; index < last; ++index)
      {
        columns[index].EmptyCellsOnly = false;
      }
    }
    return tableWidth;
  }

  void BoxLayout::DistributeTableColumnWidths(List<TableColumnLayout> &columns, float tableWidth,
                                              bool hasPercent) noexcept
  {
    auto available = tableWidth;
    auto fixedCount = 0;
    size_t nonEmptyAutoCount = 0;
    auto totalAuto = Maybe<float> {};
    auto totalFixed = 0.f;
    auto totalPercent = 0.f;
    auto allocatedAuto = 0.f;
    size_t emptyAutoCount = 0;
    auto havePercent = false;
    for (auto &column : columns)
    {
      column.Computed = column.Minimum;
      available -= column.Minimum;
      switch (column.Type)
      {
        case TableColumnWidthType::Fixed:
          ++fixedCount;
          totalFixed += column.Maximum;
          break;
        case TableColumnWidthType::Percent:
          havePercent = true;
          totalPercent += column.Width;
          break;
        case TableColumnWidthType::Auto:
          if (column.EmptyCellsOnly)
          {
            ++emptyAutoCount;
          }
          else
          {
            ++nonEmptyAutoCount;
            totalAuto = totalAuto.value_or(0.f) + column.Maximum;
            allocatedAuto += column.Minimum;
          }
          break;
      }
    }

    if (available > 0 && havePercent)
    {
      for (auto &column : columns)
      {
        if (column.Type == TableColumnWidthType::Percent)
        {
          // In layout units, as a used percentage is.
          auto width = std::max(column.Minimum, LayoutUnit(tableWidth * column.Width / 100).ToFloat());
          available += column.Computed - width;
          column.Computed = width;
        }
      }
      if (totalPercent > 100)
      {
        // Over 100%: the last columns give the excess back.
        auto excess = tableWidth * (totalPercent - 100) / 100;
        for (auto it = columns.rbegin(); it != columns.rend(); ++it)
        {
          if (it->Type != TableColumnWidthType::Percent)
          {
            continue;
          }
          auto reduction = std::min(it->Computed, excess);
          excess -= reduction;
          auto width = std::max(it->Minimum, it->Computed - reduction);
          available += it->Computed - width;
          it->Computed = width;
        }
      }
    }

    if (available > 0)
    {
      for (auto &column : columns)
      {
        if (column.Type == TableColumnWidthType::Fixed && column.Width > column.Computed)
        {
          available += column.Computed - column.Width;
          column.Computed = column.Width;
        }
      }
    }

    if (available > 0 && nonEmptyAutoCount)
    {
      available += allocatedAuto;
      auto equalWidth =
        *totalAuto ? Maybe<float> {} : Maybe<float>(available / static_cast<float>(nonEmptyAutoCount));
      for (auto &column : columns)
      {
        if (column.Type != TableColumnWidthType::Auto || column.EmptyCellsOnly)
        {
          continue;
        }
        column.Computed =
          std::max(column.Computed, equalWidth ? *equalWidth : available * column.Maximum / *totalAuto);
        available -= column.Computed;
        if (!equalWidth)
        {
          *totalAuto -= column.Maximum;
          if (*totalAuto <= 0)
          {
            break;
          }
        }
      }
    }

    if (available > 0 && fixedCount)
    {
      for (auto &column : columns)
      {
        if (column.Type == TableColumnWidthType::Fixed)
        {
          auto width = available * column.Maximum / totalFixed;
          available -= width;
          totalFixed -= column.Maximum;
          column.Computed += width;
        }
      }
    }

    if (available > 0 && hasPercent && totalPercent < 100)
    {
      for (auto &column : columns)
      {
        if (column.Type == TableColumnWidthType::Percent)
        {
          auto width = available * column.Width / totalPercent;
          available -= width;
          totalPercent -= column.Width;
          column.Computed += width;
          if (!available || !totalPercent)
          {
            break;
          }
        }
      }
    }

    if (available > 0 && columns.size() > emptyAutoCount)
    {
      auto total = static_cast<float>(columns.size() - emptyAutoCount);
      for (auto it = columns.rbegin(); it != columns.rend(); ++it)
      {
        // Auto columns with only empty cells get none.
        if (it->Type == TableColumnWidthType::Auto && it->EmptyCellsOnly)
        {
          continue;
        }
        auto width = available / total;
        available -= width;
        total -= 1;
        it->Computed += width;
      }
    }

    if (available > 0 && emptyAutoCount && columns.size() == emptyAutoCount)
    {
      auto width = available / static_cast<float>(emptyAutoCount);
      for (auto &column : columns)
      {
        column.Computed = width;
        available -= width;
      }
    }

    for (auto type : {TableColumnWidthType::Auto, TableColumnWidthType::Fixed, TableColumnWidthType::Percent})
    {
      if (available >= 0)
      {
        break;
      }
      // Over-allocated: take it back in proportion to how far each column is over its minimum.
      auto beyondMinimum = 0.f;
      for (const auto &column : columns)
      {
        if (column.Type == type)
        {
          beyondMinimum += column.Computed - column.Minimum;
        }
      }
      for (auto it = columns.rbegin(); it != columns.rend() && beyondMinimum > 0; ++it)
      {
        if (it->Type != type)
        {
          continue;
        }
        auto overMinimum = it->Computed - it->Minimum;
        auto reduction = available * overMinimum / beyondMinimum;
        it->Computed += reduction;
        available -= reduction;
        beyondMinimum -= overMinimum;
        if (available >= 0)
        {
          break;
        }
      }
    }
  }
}
