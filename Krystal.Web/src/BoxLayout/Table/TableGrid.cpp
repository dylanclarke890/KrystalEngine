#include "Krystal.Web/BoxLayout/Table/TableGrid.hpp"
#include "Krystal.Web/BoxLayout/Block/FlowCoordinates.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Tables/Computed/TablesQueries.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableCellElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTableColElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace krys::web::layout
{
  Pair<size_t, size_t> TableCellSpans(const BoxTree &tree, const ElementBox &cell) noexcept
  {
    auto *element = tree.GeneratingElement(cell);
    auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
    if (auto *cellElement = htmlElement ? DynamicDowncast<HTMLTableCellElement>(*htmlElement) : nullptr)
    {
      return {cellElement->ColSpan(), cellElement->RowSpan()};
    }
    if (auto *mathCell = element ? DynamicDowncast<MathMLElement>(*element) : nullptr)
    {
      return {mathCell->ColSpan(), mathCell->RowSpan()};
    }
    return {1, 1};
  }

  TableGrid BuildTableGrid(const BoxTree &tree, const ElementBox &table) noexcept
  {
    auto grid = TableGrid {};
    auto span = [&](const ElementBox &column) -> size_t
    {
      auto *element = tree.GeneratingElement(column);
      auto *htmlElement = element ? DynamicDowncast<HTMLElement>(*element) : nullptr;
      auto *columnElement = htmlElement ? DynamicDowncast<HTMLTableColElement>(*htmlElement) : nullptr;
      return columnElement ? columnElement->Span() : 1;
    };
    auto addColumn = [&](const ElementBox &column, const ElementBox *group)
    {
      auto isGroup = column.Style().Display() == css::computed::Display::TableColumnGroup;
      grid.Columns.push_back({&column, group, isGroup, isGroup && column.FirstChild(), span(column),
                              column.PreviousSibling() != nullptr, column.NextSibling() != nullptr});
    };
    const ElementBox *header = nullptr;
    const ElementBox *footer = nullptr;
    List<const ElementBox *> bodies;
    for (auto *child = table.FirstChild(); child; child = child->NextSibling())
    {
      const auto &rowGroup = Downcast<ElementBox>(*child);
      auto display = rowGroup.Style().Display();
      if (display == css::computed::Display::TableCaption)
      {
        grid.Captions.push_back(&rowGroup);
      }
      else if (display == css::computed::Display::TableColumn)
      {
        addColumn(rowGroup, nullptr);
      }
      else if (display == css::computed::Display::TableColumnGroup)
      {
        addColumn(rowGroup, nullptr);
        for (auto *column = rowGroup.FirstChild(); column; column = column->NextSibling())
        {
          addColumn(Downcast<ElementBox>(*column), &rowGroup);
        }
      }
      else if (display == css::computed::Display::TableHeaderGroup && !header)
      {
        header = &rowGroup;
      }
      else if (display == css::computed::Display::TableFooterGroup && !footer)
      {
        footer = &rowGroup;
      }
      else
      {
        bodies.push_back(&rowGroup);
      }
    }
    if (!bodies.empty())
    {
      grid.FirstBody = header ? 1 : 0;
    }
    if (header)
    {
      bodies.insert(bodies.begin(), header);
    }
    if (footer)
    {
      bodies.push_back(footer);
    }

    // Cells are placed in columns first, which become effective columns once every cell's end is known.
    List<size_t> columnEnds;
    for (const auto *rowGroup : bodies)
    {
      auto &gridRowGroup = grid.RowGroups.emplace_back();
      gridRowGroup.RowGroup = rowGroup;
      for (auto *row = rowGroup->FirstChild(); row; row = row->NextSibling())
      {
        gridRowGroup.Rows.push_back(&Downcast<ElementBox>(*row));
      }
      auto rowCount = gridRowGroup.Rows.size();
      // The row each column is taken until, by the cells from rows above.
      List<size_t> takenUntil;
      for (size_t rowIndex = 0; rowIndex < rowCount; ++rowIndex)
      {
        size_t column = 0;
        for (auto *cell = gridRowGroup.Rows[rowIndex]->FirstChild(); cell; cell = cell->NextSibling())
        {
          while (column < takenUntil.size() && takenUntil[column] > rowIndex)
          {
            ++column;
          }
          const auto &cellBox = Downcast<ElementBox>(*cell);
          auto [columnSpan, rowSpan] = TableCellSpans(tree, cellBox);
          rowSpan = rowSpan ? std::min(rowSpan, rowCount - rowIndex) : rowCount - rowIndex;
          takenUntil.resize(std::max(takenUntil.size(), column + columnSpan));
          for (auto taken = column; taken < column + columnSpan; ++taken)
          {
            takenUntil[taken] = rowIndex + rowSpan;
          }
          gridRowGroup.Cells.push_back({&cellBox, rowIndex, rowSpan, column, columnSpan, columnSpan, column});
          columnEnds.push_back(column + columnSpan);
          column += columnSpan;
        }
      }
    }
    // The fixed table layout splits and adds columns where columns and column groups end too.
    if (css::computed::IsFixedTableLayout(table.Style()))
    {
      size_t end = 0;
      for (const auto &column : grid.Columns)
      {
        if (!column.IsGroupWithColumns)
        {
          end += column.Span;
          columnEnds.push_back(end);
        }
      }
    }
    std::ranges::sort(columnEnds);
    columnEnds.erase(std::unique(columnEnds.begin(), columnEnds.end()), columnEnds.end());
    grid.ColumnCount = columnEnds.size();
    grid.ColumnEnds = columnEnds;
    for (auto &rowGroup : grid.RowGroups)
    {
      for (auto &cell : rowGroup.Cells)
      {
        // A cell starts where another ends (or at 0), and ends at an effective column's end.
        auto start =
          static_cast<size_t>(std::ranges::upper_bound(columnEnds, cell.Column) - columnEnds.begin());
        auto end = static_cast<size_t>(std::ranges::lower_bound(columnEnds, cell.Column + cell.ColumnSpan)
                                       - columnEnds.begin());
        cell.Column = start;
        cell.ColumnSpan = end - start + 1;
      }
      rowGroup.Slots.assign(rowGroup.Rows.size(), List<Maybe<size_t>>(grid.ColumnCount));
      for (size_t index = 0; index < rowGroup.Cells.size(); ++index)
      {
        const auto &cell = rowGroup.Cells[index];
        for (auto row = cell.Row; row < cell.Row + cell.RowSpan; ++row)
        {
          for (auto column = cell.Column; column < cell.Column + cell.ColumnSpan; ++column)
          {
            if (!rowGroup.Slots[row][column])
            {
              rowGroup.Slots[row][column] = index;
            }
          }
        }
      }
    }
    return grid;
  }

  Maybe<TableColumnPosition> TableColumnAt(const TableGrid &grid, size_t column) noexcept
  {
    size_t count = 0;
    for (size_t index = 0; index < grid.Columns.size(); ++index)
    {
      const auto &entry = grid.Columns[index];
      if (entry.IsGroupWithColumns)
      {
        continue;
      }
      auto start = count;
      count += entry.Span;
      if (count > column)
      {
        return TableColumnPosition {index, start == column, start + entry.Span - 1 == column};
      }
    }
    return {};
  }

  size_t TableEffectiveColumnOf(const TableGrid &grid, size_t column) noexcept
  {
    return static_cast<size_t>(std::ranges::upper_bound(grid.ColumnEnds, column) - grid.ColumnEnds.begin());
  }

  size_t TableEffectiveColumnSpan(const TableGrid &grid, size_t column) noexcept
  {
    return grid.ColumnEnds[column] - (column ? grid.ColumnEnds[column - 1] : 0);
  }

  TableCellWidth TableWidthOf(const Box &box) noexcept
  {
    const auto &style = box.Style();
    const auto &width = BlockLayoutFlowWidth(box);
    const auto &maximumWidth = BlockLayoutFlowMaxWidth(box);
    if (auto fixed = width.TryFixed())
    {
      auto zoom = style.UsedZoomForLength();
      auto used = css::ToUsed<float>(*fixed, zoom);
      if (auto maximum = maximumWidth.TryFixed())
      {
        used = std::min(used, css::ToUsed<float>(*maximum, zoom));
      }
      if (auto minimum = BlockLayoutFlowMinWidth(box).TryFixed())
      {
        used = std::max(used, css::ToUsed<float>(*minimum, zoom));
      }
      return {TableColumnWidthType::Fixed, used};
    }
    if (auto percentage = width.TryPercentage())
    {
      auto maximum = maximumWidth.TryPercentage();
      return {TableColumnWidthType::Percent,
              maximum ? std::min(percentage->Value, maximum->Value) : percentage->Value};
    }
    return {TableColumnWidthType::Auto, 0, width.IsCalculated()};
  }

  TableCellWidth TableCellSpecifiedWidth(const TableGrid &grid, const TableGridCell &cell,
                                         LayoutUnit borderAndPadding) noexcept
  {
    if (!BlockLayoutFlowWidth(*cell.Box).IsAuto())
    {
      return TableWidthOf(*cell.Box);
    }
    auto column = TableColumnAt(grid, cell.RealColumn);
    if (!column)
    {
      return {};
    }
    auto sum = 0_lu;
    for (size_t count = 0, index = column->Index;
         count < cell.ColSpanAttribute && index < grid.Columns.size(); ++count, ++index)
    {
      auto columnWidth = TableWidthOf(*grid.Columns[index].Box);
      if (columnWidth.Type != TableColumnWidthType::Fixed)
      {
        return cell.ColSpanAttribute > 1 ? TableCellWidth {} : columnWidth;
      }
      sum += LayoutUnit(columnWidth.Value);
    }
    return {TableColumnWidthType::Fixed, (sum > 0 ? std::max(0_lu, sum - borderAndPadding) : sum).ToFloat()};
  }

  LayoutSize TableBorderSpacing(const css::ComputedStyle &style) noexcept
  {
    if (style.BorderCollapse() == css::computed::BorderCollapse::Collapse)
    {
      return {};
    }
    auto zoom = style.UsedZoomForLength();
    return {css::ToUsed<LayoutUnit>(style.BorderSpacing()->Width(), zoom),
            css::ToUsed<LayoutUnit>(style.BorderSpacing()->Height(), zoom)};
  }

  TableRowHeight TableRowSpecifiedHeight(const ElementBox &row,
                                         const List<const ElementBox *> &cells) noexcept
  {
    auto height = TableRowHeight {};
    const auto &rowHeight = row.Style().LogicalHeight();
    if (auto fixed = rowHeight.TryFixed())
    {
      height.Fixed = css::ToUsed<float>(*fixed, row.Style().UsedZoomForLength());
    }
    else if (auto percentage = rowHeight.TryPercentage())
    {
      height.Percent = percentage->Value;
    }
    for (const auto *cell : cells)
    {
      const auto &cellHeight = BlockLayoutFlowHeight(*cell);
      if (auto percentage = cellHeight.TryPercentage(); percentage && percentage->Value > 0)
      {
        if (!height.Percent || *height.Percent < percentage->Value)
        {
          height.Percent = percentage->Value;
        }
      }
      else if (auto fixed = cellHeight.TryFixed(); fixed && fixed->IsPositive())
      {
        auto value = css::ToUsed<float>(*fixed, cell->Style().UsedZoomForLength());
        if (height.IsAuto() || (height.Fixed && !height.Percent && *height.Fixed < value))
        {
          height.Fixed = value;
        }
      }
    }
    return height;
  }

  void DistributeExtraTableRowHeight(List<LayoutUnit> &rowPositions, const List<TableRowHeight> &rowHeights,
                                     LayoutUnit extra, bool hasNextSibling) noexcept
  {
    auto rowCount = rowHeights.size();
    if (!extra || !rowCount || (!rowPositions[rowCount] && hasNextSibling))
    {
      return;
    }
    size_t autoCount = 0;
    auto totalPercent = 0;
    for (const auto &height : rowHeights)
    {
      if (height.IsAuto())
      {
        ++autoCount;
      }
      else if (height.Percent)
      {
        totalPercent += static_cast<int32>(*height.Percent);
      }
    }

    if (totalPercent)
    {
      auto totalHeight = rowPositions[rowCount] + extra;
      auto added = 0_lu;
      totalPercent = std::min(totalPercent, 100);
      auto rowHeight = rowPositions[1] - rowPositions[0];
      for (size_t row = 0; row < rowCount; ++row)
      {
        if (auto percent = rowHeights[row].Percent; totalPercent > 0 && percent)
        {
          // A row never shrinks.
          auto toAdd =
            std::max(0_lu, std::min(extra, LayoutUnit((totalHeight * *percent / 100) - rowHeight)));
          added += toAdd;
          extra -= toAdd;
          totalPercent -= static_cast<int32>(*percent);
        }
        if (row < rowCount - 1)
        {
          rowHeight = rowPositions[row + 2] - rowPositions[row + 1];
        }
        rowPositions[row + 1] += added;
      }
    }

    if (autoCount)
    {
      auto added = 0_lu;
      for (size_t row = 0; row < rowCount; ++row)
      {
        if (autoCount > 0 && rowHeights[row].IsAuto())
        {
          auto toAdd = extra / static_cast<int32>(autoCount);
          added += toAdd;
          extra -= toAdd;
          --autoCount;
        }
        rowPositions[row + 1] += added;
      }
    }

    if (extra > 0 && rowPositions[rowCount])
    {
      auto totalRowHeight = rowPositions[rowCount];
      auto added = 0_lu;
      auto previousPosition = rowPositions[0];
      for (size_t row = 0; row < rowCount; ++row)
      {
        added += extra * (rowPositions[row + 1] - previousPosition) / totalRowHeight;
        previousPosition = rowPositions[row + 1];
        rowPositions[row + 1] += added;
      }
    }
  }

  bool TableCellHidesEmptyCell(const ElementBox &cell, bool collapsed) noexcept
  {
    if (collapsed || cell.Style().EmptyCells() != css::computed::EmptyCells::Hide)
    {
      return false;
    }
    for (auto *child = cell.FirstChild(); child; child = child->NextSibling())
    {
      auto *text = DynamicDowncast<InlineTextBox>(*child);
      if (!text || !css::computed::CollapsesWhiteSpace(text->Style().WhiteSpaceCollapse())
          || !std::ranges::all_of(text->Content(),
                                  [](char8_t character)
                                  {
                                    return character == u8' ' || character == u8'\t' || character == u8'\n'
                                           || character == u8'\r' || character == u8'\f';
                                  }))
      {
        return false;
      }
    }
    return true;
  }

  List<size_t> TableRowStarts(const TableGridRowGroup &rowGroup) noexcept
  {
    List<size_t> starts;
    starts.reserve(rowGroup.Rows.size() + 1);
    size_t index = 0;
    for (size_t row = 0; row < rowGroup.Rows.size(); ++row)
    {
      starts.push_back(index);
      while (index < rowGroup.Cells.size() && rowGroup.Cells[index].Row == row)
      {
        ++index;
      }
    }
    krys_debug_assert(index == rowGroup.Cells.size());
    starts.push_back(rowGroup.Cells.size());
    return starts;
  }

  void MoveTableCellContent(BoxFragment &fragment, LayoutUnit offset) noexcept
  {
    for (auto &child : fragment.Children)
    {
      child.BorderBoxRect.Move(0_lu, offset);
      if (child.RareData().ColumnRowTop)
      {
        *child.EnsureRareData().ColumnRowTop += offset;
      }
    }
    if (!fragment.RareData().ColumnSets.empty())
    {
      for (auto &columnSet : fragment.EnsureRareData().ColumnSets)
      {
        columnSet.Top += offset;
      }
    }
    for (auto &line : fragment.Lines)
    {
      line.LineBoxRect.Move(0_lu, offset);
      line.RootInlineBoxRect.Move(0_lu, offset);
      line.ScrollableOverflow.Move(0_lu, offset);
      line.ContentTop += offset;
      line.ContentBottom += offset;
      if (line.EllipsisRect)
      {
        line.EllipsisRect->Move(0_lu, offset);
      }
      if (line.PaintedBounds)
      {
        line.PaintedBounds->Move(0_lu, offset);
      }
      for (auto &item : line.Items)
      {
        item.Rect.Move(0_lu, offset);
        item.InkOverflow.Move(0_lu, offset);
        item.TextTop += offset.ToFloat();
      }
    }
  }
}
