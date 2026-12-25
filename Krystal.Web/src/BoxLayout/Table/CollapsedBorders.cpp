#include "Krystal.Web/BoxLayout/Table/CollapsedBorders.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFlow.hpp"
#include "Krystal.Web/BoxLayout/Columns/ColumnFragments.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Computed/PositionArea.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToUsed.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"

#include <algorithm>
#include <cstddef>
#include <ranges>

namespace krys::web::layout
{
  KRYS_NODISCARD const css::computed::BorderSide &TableBorderSideOf(const css::ComputedStyle &style,
                                                                    TableBorderSide side) noexcept
  {
    switch (side)
    {
      case TableBorderSide::Top:    return style.BorderTop();
      case TableBorderSide::Right:  return style.BorderRight();
      case TableBorderSide::Bottom: return style.BorderBottom();
      case TableBorderSide::Left:   return style.BorderLeft();
    }
    return style.BorderTop();
  }

  KRYS_NODISCARD CollapsedBorder TableCollapsedBorderOf(const ElementBox &box, TableBorderSide side,
                                                        BorderPrecedence precedence) noexcept
  {
    const auto &style = box.Style();
    constexpr Array<css::PropertyId, 4> colourProperties {
      css::PropertyId::BorderTopColor, css::PropertyId::BorderRightColor, css::PropertyId::BorderBottomColor,
      css::PropertyId::BorderLeftColor};
    return {TableBorderSideOf(style, side),
            style.ColorResolvingCurrentColor(colourProperties[static_cast<size_t>(side)]), precedence,
            style.UsedZoomForLength()};
  }

  KRYS_NODISCARD bool CollapsedBorderLoses(const CollapsedBorder &first,
                                           const CollapsedBorder &second) noexcept
  {
    if (!second.Exists())
    {
      return false;
    }
    if (!first.Exists())
    {
      return true;
    }
    if (first.Style() == css::computed::BorderStyle::Hidden)
    {
      return false;
    }
    if (second.Style() == css::computed::BorderStyle::Hidden)
    {
      return true;
    }
    if (second.Style() == css::computed::BorderStyle::None)
    {
      return false;
    }
    if (first.Style() == css::computed::BorderStyle::None)
    {
      return true;
    }
    if (first.Width() != second.Width())
    {
      return first.Width() < second.Width();
    }
    if (first.Style() != second.Style())
    {
      return first.Style() < second.Style();
    }
    return first.Precedence() < second.Precedence();
  }

  KRYS_NODISCARD CollapsedBorder ChooseCollapsedBorder(const CollapsedBorder &first,
                                                       const CollapsedBorder &second) noexcept
  {
    const auto &border = CollapsedBorderLoses(first, second) ? second : first;
    return border.Style() == css::computed::BorderStyle::Hidden ? CollapsedBorder() : border;
  }

  KRYS_NODISCARD Maybe<TableCollapsedBorders> ResolveTableCollapsedBorders(const ElementBox &table,
                                                                           const TableGrid &grid) noexcept
  {
    const auto &style = table.Style();
    if (style.BorderCollapse() != css::computed::BorderCollapse::Collapse)
    {
      return {};
    }
    // The conflicts are resolved by the grid's sides: Top and Bottom below are its block start and end,
    // Left and Right its inline start and end, which the table's writing mode puts on the boxes' sides.
    auto writingMode = style.GetWritingMode();
    auto rightToLeft = !writingMode.IsBidiLTR();
    auto physical = [&](TableBorderSide side)
    {
      auto logicalSide = side == TableBorderSide::Top      ? LogicalBoxSide::BlockStart
                         : side == TableBorderSide::Bottom ? LogicalBoxSide::BlockEnd
                         : side == TableBorderSide::Left   ? LogicalBoxSide::InlineStart
                                                           : LogicalBoxSide::InlineEnd;
      switch (MapSideLogicalToPhysical(writingMode, logicalSide))
      {
        case BoxSide::Top:    return TableBorderSide::Top;
        case BoxSide::Right:  return TableBorderSide::Right;
        case BoxSide::Bottom: return TableBorderSide::Bottom;
        case BoxSide::Left:   break;
      }
      return TableBorderSide::Left;
    };
    // Whether the half of a border on the box side @p side, a logical side of block layout's, is on its
    // physical top or left, where a cell rounds it up and the table down.
    auto onTopOrLeft = [&](LogicalBoxSide side)
    {
      auto physicalSide = BlockLayoutPhysicalSide(writingMode, side);
      return physicalSide == BoxSide::Top || physicalSide == BoxSide::Left;
    };
    auto borderOf = [&](const ElementBox &box, TableBorderSide side, BorderPrecedence precedence)
    {
      return TableCollapsedBorderOf(box, physical(side), precedence);
    };
    auto deviceScaleFactor = style.DeviceScaleFactor();
    auto half = [&](const CollapsedBorder &border, bool roundUp)
    {
      return border.Exists() ? CollapsedBorder::AdjustedCollapsedBorderWidth(border.Width().ToFloat(),
                                                                             deviceScaleFactor, roundUp)
                             : 0_lu;
    };
    auto cellAt = [&](size_t group, size_t row, size_t column) -> const TableGridCell *
    {
      const auto &rowGroup = grid.RowGroups[group];
      if (row >= rowGroup.Rows.size() || column >= grid.ColumnCount)
      {
        return nullptr;
      }
      auto index = rowGroup.Slots[row][column];
      return index ? &rowGroup.Cells[*index] : nullptr;
    };
    auto groupAbove = [&](size_t group) -> Maybe<size_t>
    {
      while (group-- > 0)
      {
        if (!grid.RowGroups[group].Rows.empty())
        {
          return group;
        }
      }
      return {};
    };
    auto groupBelow = [&](size_t group) -> Maybe<size_t>
    {
      for (++group; group < grid.RowGroups.size(); ++group)
      {
        if (!grid.RowGroups[group].Rows.empty())
        {
          return group;
        }
      }
      return {};
    };

    // Each border competes with the next in turn, until a hidden one ends it.
    struct Conflict
    {
      CollapsedBorder Result;

      /// @brief Competes with @p other, which wins a tie if @p otherFirst is set.
      void Against(const CollapsedBorder &other, bool otherFirst = false) noexcept
      {
        if (Result.Exists())
        {
          Result = otherFirst ? ChooseCollapsedBorder(other, Result) : ChooseCollapsedBorder(Result, other);
        }
      }
    };

    auto columnEntry = [&](size_t column) -> Pair<const TableGridColumn *, Maybe<TableColumnPosition>>
    {
      auto position = TableColumnAt(grid, column);
      return {position ? &grid.Columns[position->Index] : nullptr, position};
    };
    // The column's border on @p side, and its column group's if it's on its edge, or a column group's with
    // no columns if @p side is its edge.
    auto againstColumn = [&](Conflict &conflict, size_t column, TableBorderSide side, bool otherFirst)
    {
      auto [entry, position] = columnEntry(column);
      if (!entry)
      {
        return;
      }
      auto isStartSide = side == TableBorderSide::Left;
      if (entry->IsGroup)
      {
        if (isStartSide ? position->IsStart : position->IsEnd)
        {
          conflict.Against(borderOf(*entry->Box, side, BorderPrecedence::ColumnGroup), otherFirst);
        }
        return;
      }
      conflict.Against(borderOf(*entry->Box, side, BorderPrecedence::Column), otherFirst);
      if (entry->Group && !(isStartSide ? entry->HasPreviousSibling : entry->HasNextSibling))
      {
        conflict.Against(borderOf(*entry->Group, side, BorderPrecedence::ColumnGroup), otherFirst);
      }
    };
    // At the table's top or bottom, its column's and column group's.
    auto againstColumnEnds = [&](Conflict &conflict, size_t column, TableBorderSide side)
    {
      auto [entry, position] = columnEntry(column);
      if (entry)
      {
        conflict.Against(borderOf(*entry->Box, side, BorderPrecedence::Column));
        if (entry->Group)
        {
          conflict.Against(borderOf(*entry->Group, side, BorderPrecedence::ColumnGroup));
        }
      }
    };

    // A cell's left border competes with the cell before's right one, which wins a tie, then at the table's
    // left its row's and row group's, its column's, the column before's, and the table's.
    auto left = [&](size_t group, const TableGridCell &cell)
    {
      const auto &rowGroup = grid.RowGroups[group];
      auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Left, BorderPrecedence::Cell)};
      const auto *before = cell.Column ? cellAt(group, cell.Row, cell.Column - 1) : nullptr;
      if (before)
      {
        conflict.Against(borderOf(*before->Box, TableBorderSide::Right, BorderPrecedence::Cell), true);
      }
      auto isAtTable = !cell.Column;
      if (isAtTable)
      {
        conflict.Against(borderOf(*rowGroup.Rows[cell.Row], TableBorderSide::Left, BorderPrecedence::Row));
        conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Left, BorderPrecedence::RowGroup));
      }
      againstColumn(conflict, cell.RealColumn, TableBorderSide::Left, false);
      if (before)
      {
        againstColumn(conflict, cell.RealColumn - 1, TableBorderSide::Right, true);
      }
      if (isAtTable)
      {
        conflict.Against(borderOf(table, TableBorderSide::Left, BorderPrecedence::Table));
      }
      return conflict.Result;
    };
    auto right = [&](size_t group, const TableGridCell &cell)
    {
      const auto &rowGroup = grid.RowGroups[group];
      auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Right, BorderPrecedence::Cell)};
      auto isAtTable = cell.Column + cell.ColumnSpan >= grid.ColumnCount;
      if (const auto *after = isAtTable ? nullptr : cellAt(group, cell.Row, cell.Column + cell.ColumnSpan))
      {
        conflict.Against(borderOf(*after->Box, TableBorderSide::Left, BorderPrecedence::Cell));
      }
      if (isAtTable)
      {
        conflict.Against(borderOf(*rowGroup.Rows[cell.Row], TableBorderSide::Right, BorderPrecedence::Row));
        conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Right, BorderPrecedence::RowGroup));
      }
      againstColumn(conflict, cell.RealColumn + cell.ColSpanAttribute - 1, TableBorderSide::Right, false);
      if (!isAtTable)
      {
        againstColumn(conflict, cell.RealColumn + cell.ColSpanAttribute, TableBorderSide::Left, false);
      }
      if (isAtTable)
      {
        conflict.Against(borderOf(table, TableBorderSide::Right, BorderPrecedence::Table));
      }
      return conflict.Result;
    };
    // A cell's top border competes with the cell above's bottom one, then its row's top, the row above's
    // bottom and, in its row group's first row, its row group's top and the row group above's bottom, or
    // its column's top and the table's. The ones above win a tie.
    auto top = [&](size_t group, const TableGridCell &cell)
    {
      const auto &rowGroup = grid.RowGroups[group];
      auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Top, BorderPrecedence::Cell)};
      const TableGridCell *above = nullptr;
      const ElementBox *rowAbove = nullptr;
      if (cell.Row)
      {
        above = cellAt(group, cell.Row - 1, cell.Column);
        rowAbove = rowGroup.Rows[cell.Row - 1];
      }
      else if (auto previous = groupAbove(group))
      {
        above = cellAt(*previous, grid.RowGroups[*previous].Rows.size() - 1, cell.Column);
        rowAbove = grid.RowGroups[*previous].Rows.back();
      }
      if (above)
      {
        conflict.Against(borderOf(*above->Box, TableBorderSide::Bottom, BorderPrecedence::Cell), true);
      }
      conflict.Against(borderOf(*rowGroup.Rows[cell.Row], TableBorderSide::Top, BorderPrecedence::Row));
      if (above)
      {
        conflict.Against(borderOf(*rowAbove, TableBorderSide::Bottom, BorderPrecedence::Row), true);
      }
      if (cell.Row)
      {
        return conflict.Result;
      }
      conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Top, BorderPrecedence::RowGroup));
      if (auto previous = groupAbove(group))
      {
        conflict.Against(
          borderOf(*grid.RowGroups[*previous].RowGroup, TableBorderSide::Bottom, BorderPrecedence::RowGroup),
          true);
        return conflict.Result;
      }
      againstColumnEnds(conflict, cell.RealColumn, TableBorderSide::Top);
      conflict.Against(borderOf(table, TableBorderSide::Top, BorderPrecedence::Table));
      return conflict.Result;
    };
    auto bottom = [&](size_t group, const TableGridCell &cell)
    {
      const auto &rowGroup = grid.RowGroups[group];
      auto conflict = Conflict {borderOf(*cell.Box, TableBorderSide::Bottom, BorderPrecedence::Cell)};
      const TableGridCell *below = nullptr;
      const ElementBox *rowBelow = nullptr;
      auto isInLastRow = cell.Row + cell.RowSpan >= rowGroup.Rows.size();
      if (!isInLastRow)
      {
        below = cellAt(group, cell.Row + cell.RowSpan, cell.Column);
        rowBelow = below ? rowGroup.Rows[below->Row] : nullptr;
      }
      else if (auto next = groupBelow(group))
      {
        below = cellAt(*next, 0, cell.Column);
        rowBelow = below ? grid.RowGroups[*next].Rows[below->Row] : nullptr;
      }
      if (below)
      {
        conflict.Against(borderOf(*below->Box, TableBorderSide::Top, BorderPrecedence::Cell));
      }
      // The bottom of the last row it spans, where its bottom edge is. (The render tree takes its first
      // row's.)
      conflict.Against(borderOf(*rowGroup.Rows[cell.Row + cell.RowSpan - 1], TableBorderSide::Bottom,
                                BorderPrecedence::Row));
      if (below)
      {
        conflict.Against(borderOf(*rowBelow, TableBorderSide::Top, BorderPrecedence::Row));
      }
      if (!isInLastRow)
      {
        return conflict.Result;
      }
      conflict.Against(borderOf(*rowGroup.RowGroup, TableBorderSide::Bottom, BorderPrecedence::RowGroup));
      if (auto next = groupBelow(group))
      {
        conflict.Against(
          borderOf(*grid.RowGroups[*next].RowGroup, TableBorderSide::Top, BorderPrecedence::RowGroup));
        return conflict.Result;
      }
      againstColumnEnds(conflict, cell.RealColumn, TableBorderSide::Bottom);
      conflict.Against(borderOf(table, TableBorderSide::Bottom, BorderPrecedence::Table));
      return conflict.Result;
    };

    auto borders = TableCollapsedBorders {};
    for (size_t group = 0; group < grid.RowGroups.size(); ++group)
    {
      auto &cells = borders.Cells.emplace_back();
      for (const auto &cell : grid.RowGroups[group].Cells)
      {
        auto &cellBorders = cells.emplace_back();
        cellBorders.Top = top(group, cell);
        cellBorders.Right = right(group, cell);
        cellBorders.Bottom = bottom(group, cell);
        cellBorders.Left = left(group, cell);
        // Its left and right are its line-left and line-right.
        if (rightToLeft)
        {
          std::swap(cellBorders.Left, cellBorders.Right);
        }
        // A cell takes the larger half of the borders at its physical top and left.
        cellBorders.Border = {half(cellBorders.Top, onTopOrLeft(LogicalBoxSide::BlockStart)),
                              half(cellBorders.Right, onTopOrLeft(LogicalBoxSide::LogicalRight)),
                              half(cellBorders.Bottom, onTopOrLeft(LogicalBoxSide::BlockEnd)),
                              half(cellBorders.Left, onTopOrLeft(LogicalBoxSide::LogicalLeft))};
      }
    }

    // The table takes the smaller half of the widest border on each of its sides, of its own, its first or
    // last row group's and row's, and their cells', unless one is hidden.
    auto widest = 0.f;
    auto widen = [&](const ElementBox &box, TableBorderSide side)
    {
      const auto &border = TableBorderSideOf(box.Style(), physical(side));
      if (border.HasVisibleStyle())
      {
        widest = std::max(widest, css::ToUsed<float>(border.Width, box.Style().UsedZoomForLength()));
      }
      return !border.HasHiddenStyle();
    };
    // At its left and right, the first row's first and last cells'.
    auto horizontal = [&](TableBorderSide side, bool roundUp)
    {
      widest = 0.f;
      if (!grid.ColumnCount || !widen(table, side))
      {
        return 0_lu;
      }
      // The render tree takes the last effective column's index as a column's here.
      if (auto column = TableColumnAt(grid, side == TableBorderSide::Left ? 0 : grid.ColumnCount - 1);
          column && !widen(*grid.Columns[column->Index].Box, side))
      {
        return 0_lu;
      }
      auto first =
        std::ranges::find_if(grid.RowGroups, [](const auto &rowGroup) { return !rowGroup.Rows.empty(); });
      if (first != grid.RowGroups.end())
      {
        if (!widen(*first->RowGroup, side))
        {
          return 0_lu;
        }
        auto group = static_cast<size_t>(first - grid.RowGroups.begin());
        if (const auto *cell = cellAt(group, 0, side == TableBorderSide::Left ? 0 : grid.ColumnCount - 1))
        {
          if (!widen(*cell->Box, side) || !widen(*first->Rows[cell->Row], side))
          {
            return 0_lu;
          }
        }
      }
      return CollapsedBorder::AdjustedCollapsedBorderWidth(widest, deviceScaleFactor, roundUp);
    };
    // At its top and bottom, the first and last row groups' first and last rows' cells', unless all of
    // those are hidden.
    auto vertical = [&](TableBorderSide side)
    {
      auto isTop = side == TableBorderSide::Top;
      auto rowGroupHalf = 0_lu;
      if (!grid.RowGroups.empty())
      {
        auto group = isTop ? size_t {0} : grid.RowGroups.size() - 1;
        const auto &rowGroup = grid.RowGroups[group];
        if (!rowGroup.Rows.empty() && grid.ColumnCount)
        {
          widest = 0.f;
          auto row = isTop ? size_t {0} : rowGroup.Rows.size() - 1;
          if (!widen(*rowGroup.RowGroup, side) || !widen(*rowGroup.Rows[row], side))
          {
            return 0_lu;
          }
          auto allHidden = true;
          for (size_t column = 0; column < grid.ColumnCount; ++column)
          {
            const auto *cell = cellAt(group, row, column);
            if (!cell || cell->Column != column)
            {
              continue;
            }
            // As at the sides, the effective column's index is taken as a column's.
            auto position = TableColumnAt(grid, column);
            const auto *columnBox = position ? grid.Columns[position->Index].Box : nullptr;
            if (TableBorderSideOf(cell->Box->Style(), physical(side)).HasHiddenStyle()
                || (columnBox && TableBorderSideOf(columnBox->Style(), physical(side)).HasHiddenStyle()))
            {
              continue;
            }
            allHidden = false;
            if (columnBox)
            {
              widen(*columnBox, side);
            }
            widen(*cell->Box, side);
          }
          if (allHidden)
          {
            return 0_lu;
          }
          rowGroupHalf = CollapsedBorder::AdjustedCollapsedBorderWidth(widest, deviceScaleFactor, !isTop);
        }
      }
      const auto &border = TableBorderSideOf(style, side);
      if (border.HasHiddenStyle())
      {
        return 0_lu;
      }
      if (!border.HasVisibleStyle())
      {
        return rowGroupHalf;
      }
      auto width = css::ToUsed<float>(border.Width, style.UsedZoomForLength());
      auto tableHalf = LayoutUnit((isTop ? width : width + 1 / deviceScaleFactor) / 2);
      return LayoutUnit(FloorToDevicePixel(std::max(rowGroupHalf, tableHalf), deviceScaleFactor));
    };
    // The table rounds the half at its physical right or bottom up, whichever side is its start.
    borders.TableBorder = {vertical(TableBorderSide::Top),
                           horizontal(rightToLeft ? TableBorderSide::Left : TableBorderSide::Right,
                                      !onTopOrLeft(LogicalBoxSide::LogicalRight)),
                           vertical(TableBorderSide::Bottom),
                           horizontal(rightToLeft ? TableBorderSide::Right : TableBorderSide::Left,
                                      !onTopOrLeft(LogicalBoxSide::LogicalLeft))};
    return borders;
  }

  KRYS_NODISCARD BlockLayoutBoxEdges TableBoxEdges(const Box &table, LayoutUnit containingBlockWidth,
                                                   const Maybe<TableCollapsedBorders> &collapsed) noexcept
  {
    auto edges = ResolveBlockLayoutBoxEdges(table, containingBlockWidth);
    if (collapsed)
    {
      edges.Border = collapsed->TableBorder;
      edges.Padding = {};
    }
    return edges;
  }

  KRYS_NODISCARD BlockLayoutBoxEdges TableCellBoxEdges(const ElementBox &cell,
                                                       LayoutUnit containingBlockWidth,
                                                       const Maybe<TableCollapsedBorders> &collapsed,
                                                       size_t group, size_t index) noexcept
  {
    // An orthogonal cell's borders and padding are on its own sides, and taken on its table's.
    auto edges = ResolveBlockLayoutBoxEdges(cell, containingBlockWidth);
    edges.Border = BlockLayoutEdgesOnFlowSides(cell, edges.Border);
    edges.Padding = BlockLayoutEdgesOnFlowSides(cell, edges.Padding);
    if (collapsed)
    {
      edges.Border = collapsed->Cells[group][index].Border;
    }
    return edges;
  }

  void AddCollapsedBorderLines(List<CollapsedBorderLine> &lines, const TableCellCollapsedBorders &borders,
                               const LayoutRect &rect, const CollapsedBorder &border, WritingMode writingMode,
                               float deviceScaleFactor) noexcept
  {
    auto topWidth = borders.Top.Width();
    auto rightWidth = borders.Right.Width();
    auto bottomWidth = borders.Bottom.Width();
    auto leftWidth = borders.Left.Width();
    auto outside = [&](LayoutUnit width, LogicalBoxSide side)
    {
      auto physicalSide = BlockLayoutPhysicalSide(writingMode, side);
      return CollapsedBorder::AdjustedCollapsedBorderWidth(width.ToFloat(), deviceScaleFactor,
                                                           physicalSide == BoxSide::Right
                                                             || physicalSide == BoxSide::Bottom);
    };
    auto left = outside(leftWidth, LogicalBoxSide::LogicalLeft);
    auto top = outside(topWidth, LogicalBoxSide::BlockStart);
    auto right = outside(rightWidth, LogicalBoxSide::LogicalRight);
    auto bottom = outside(bottomWidth, LogicalBoxSide::BlockEnd);
    auto borderRect =
      LayoutRect(rect.X() - left, rect.Y() - top, rect.Width() + left + right, rect.Height() + top + bottom);
    auto add = [&](const CollapsedBorder &side, LayoutUnit width, const LayoutRect &line, BoxSide boxSide)
    {
      auto style = CollapsedBorderStyle(side.Style());
      if (side.Exists() && style > css::computed::BorderStyle::Hidden && !side.IsTransparent()
          && FloorToDevicePixel(width, deviceScaleFactor) && side.IsSameIgnoringColor(border))
      {
        lines.push_back({line, side.GetColor(), style, boxSide});
      }
    };
    add(borders.Top, topWidth, LayoutRect(borderRect.X(), borderRect.Y(), borderRect.Width(), topWidth),
        BoxSide::Top);
    add(borders.Bottom, bottomWidth,
        LayoutRect(borderRect.X(), borderRect.MaxY() - bottomWidth, borderRect.Width(), bottomWidth),
        BoxSide::Bottom);
    add(borders.Left, leftWidth, LayoutRect(borderRect.X(), borderRect.Y(), leftWidth, borderRect.Height()),
        BoxSide::Left);
    add(borders.Right, rightWidth,
        LayoutRect(borderRect.MaxX() - rightWidth, borderRect.Y(), rightWidth, borderRect.Height()),
        BoxSide::Right);
  }
}
