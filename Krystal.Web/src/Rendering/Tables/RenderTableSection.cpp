/*
 * Copyright (C) 1997 Martin Jones (mjones@kde.org)
 *           (C) 1997 Torben Weis (weis@kde.org)
 *           (C) 1998 Waldo Bastian (bastian@kde.org)
 *           (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2014-2018 Google Inc. All rights reserved.
 * Copyright (C) 2006 Alexey Proskuryakov (ap@nypop.com)
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 */

#include "Krystal.Web/Rendering/Tables/RenderTableSection.hpp"
#include "Krystal.Web/Css/Align/Computed/ItemPosition.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Display/Used/Visibility.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Html/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLFormControlElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Painting/BorderPainter.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderLayoutState.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCol.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"

namespace krys::web
{
  namespace
  {
    // Those 2 variables are used to balance the memory consumption vs the repaint time on big tables.
    constexpr uint32 MinTableSizeToUseFastPaintPathWithOverflowingCell = 75 * 75;
    constexpr float MaxAllowedOverflowingCellRatioForFastPaintPath = 0.1f;
  }

  namespace
  {
    inline void SetRowLogicalHeightToRowStyleLogicalHeight(RenderTableSection::RowStruct &row) noexcept
    {
      krys_debug_assert(row.RowRenderer);
      row.LogicalHeight = row.RowRenderer->Style().LogicalHeight();
    }

    inline void UpdateLogicalHeightForCell(RenderTableSection::RowStruct &row,
                                           const RenderTableCell *cell) noexcept
    {
      // We ignore height settings on rowspan cells.
      if (cell->RowSpan() != 1)
      {
        return;
      }

      const auto &logicalHeight =
        !cell->IsOrthogonal() ? cell->Style().LogicalHeight() : cell->Style().LogicalWidth();
      if (logicalHeight.IsPossiblyPositive())
      {
        if (auto percentageLogicalHeight = logicalHeight.TryPercentage())
        {
          if (auto percentageRowLogicalHeight = row.LogicalHeight.TryPercentage();
              !percentageRowLogicalHeight
              || percentageRowLogicalHeight->Value < percentageLogicalHeight->Value)
          {
            row.LogicalHeight = logicalHeight;
          }
        }
        else if (auto fixedLogicalHeight = logicalHeight.TryFixed())
        {
          auto usedZoom = cell->Style().UsedZoomForLength();
          if (auto fixedRowLogicalHeight = row.LogicalHeight.TryFixed();
              row.LogicalHeight.IsAuto()
              || (fixedRowLogicalHeight
                  && css::Evaluate<float>(*fixedRowLogicalHeight, usedZoom)
                       < css::Evaluate<float>(*fixedLogicalHeight, usedZoom)))
          {
            row.LogicalHeight = logicalHeight;
          }
        }
      }
    }

    KRYS_NODISCARD LayoutUnit ResolveLogicalHeightForRow(const css::computed::PreferredSize &rowLogicalHeight,
                                                         css::ZoomFactor usedZoom) noexcept
    {
      if (auto fixedRowLogicalHeight = rowLogicalHeight.TryFixed())
      {
        return css::Evaluate<LayoutUnit>(*fixedRowLogicalHeight, usedZoom);
      }
      if (rowLogicalHeight.IsCalculated())
      {
        return css::Evaluate<LayoutUnit>(rowLogicalHeight, 0_lu, usedZoom);
      }
      return 0_lu;
    }

    KRYS_NODISCARD bool ShouldFlexCellChild(const RenderTableCell &cell,
                                            const RenderBox &cellDescendant) noexcept
    {
      if (!cell.Style().LogicalHeight().IsSpecified())
      {
        return false;
      }
      if (cellDescendant.ScrollsOverflowY())
      {
        return true;
      }
      if (cellDescendant.IsBlockLevelReplacedOrAtomicInline())
      {
        return true;
      }
      return Is<HTMLFormControlElement>(cellDescendant.GetElement())
             && !Is<HTMLFieldSetElement>(cellDescendant.GetElement());
    }
  }

  RenderTableSection::RenderTableSection(Element &element, css::ComputedStyle &&style) noexcept
      : RenderBox(Type::TableSection, element, krys::move(style))
  {
    SetInline(false);
    krys_debug_assert(IsRenderTableSection());
  }

  RenderTableSection::RenderTableSection(Document &document, css::ComputedStyle &&style) noexcept
      : RenderBox(Type::TableSection, document, krys::move(style))
  {
    SetInline(false);
    krys_debug_assert(IsRenderTableSection());
  }

  // Do not add any code in below destructor. Add it to willBeDestroyed() instead.
  RenderTableSection::~RenderTableSection() noexcept = default;

  RenderTableRow *RenderTableSection::FirstRow() const noexcept
  {
    return Downcast<RenderTableRow>(FirstChild());
  }

  RenderTableRow *RenderTableSection::LastRow() const noexcept
  {
    return Downcast<RenderTableRow>(LastChild());
  }

  RenderTable *RenderTableSection::Table() const noexcept
  {
    return Downcast<RenderTable>(Parent());
  }

  void RenderTableSection::StyleDidChange(css::StyleDifference diff,
                                          const css::ComputedStyle *oldStyle) noexcept
  {
    RenderBox::StyleDidChange(diff, oldStyle);
    PropagateStyleToAnonymousChildren(StylePropagationType::AllChildren);

    if (auto *table = Table(); table && oldStyle)
    {
      table->InvalidateCollapsedBordersAfterStyleChangeIfNeeded(*oldStyle, Style());
    }
  }

  void RenderTableSection::WillBeRemovedFromTree() noexcept
  {
    RenderBox::WillBeRemovedFromTree();

    // Preventively invalidate our cells as we may be re-inserted into
    // a new table which would require us to rebuild our structure.
    SetNeedsCellRecalc();
  }

  void RenderTableSection::WillInsertTableRow(RenderTableRow &child, RenderObject *beforeChild) noexcept
  {
    if (beforeChild)
    {
      SetNeedsCellRecalc();
    }

    auto insertionRow = _cRow;
    ++_cRow;
    _cCol = 0;

    EnsureRows(_cRow);

    _grid[insertionRow].RowRenderer = &child;
    child.SetRowIndex(insertionRow);

    if (!beforeChild)
    {
      SetRowLogicalHeightToRowStyleLogicalHeight(_grid[insertionRow]);
    }
  }

  void RenderTableSection::EnsureRows(uint32 numRows) noexcept
  {
    if (numRows <= _grid.size())
    {
      return;
    }

    auto oldSize = _grid.size();
    _grid.resize(numRows);

    auto effectiveColumnCount = std::max(1u, Table()->NumEffCols());
    for (auto row = oldSize; row < _grid.size(); ++row)
    {
      _grid[row].Row.resize(effectiveColumnCount);
    }
  }

  void RenderTableSection::AddCell(RenderTableCell *cell, RenderTableRow *row) noexcept
  {
    // We don't insert the cell if we need cell recalc as our internal columns' representation
    // will have drifted from the table's representation. Also RecalcCells will call AddCell
    // at a later time after sync'ing our columns' with the table's.
    if (NeedsCellRecalc())
    {
      return;
    }

    auto rSpan = cell->RowSpan();
    auto cSpan = cell->ColSpan();
    const auto &columns = Table()->Columns();
    auto nCols = static_cast<uint32>(columns.size());
    auto insertionRow = row->RowIndex();

    // ### mozilla still seems to do the old HTML way, even for strict DTD
    // (see the annotation on table cell layouting in the CSS specs and the testcase below:
    // <TABLE border>
    // <TR><TD>1 <TD rowspan="2">2 <TD>3 <TD>4
    // <TR><TD colspan="2">5
    // </TABLE>
    while (_cCol < nCols && (CellAt(insertionRow, _cCol).HasCells() || CellAt(insertionRow, _cCol).InColSpan))
    {
      _cCol++;
    }

    UpdateLogicalHeightForCell(_grid[insertionRow], cell);

    EnsureRows(insertionRow + rSpan);

    _grid[insertionRow].RowRenderer = row;

    auto col = _cCol;
    // tell the cell where it is
    bool inColSpan = false;
    while (cSpan)
    {
      uint32 currentSpan;
      if (_cCol >= nCols)
      {
        Table()->AppendColumn(cSpan);
        currentSpan = cSpan;
      }
      else
      {
        if (cSpan < columns[_cCol].Span)
        {
          Table()->SplitColumn(_cCol, cSpan);
        }
        currentSpan = columns[_cCol].Span;
      }
      for (uint32 r = 0; r < rSpan; r++)
      {
        auto &c = CellAt(insertionRow + r, _cCol);
        krys_debug_assert(cell);
        c.Cells.push_back(cell);
        // If cells overlap then we take the slow path for painting.
        if (c.Cells.size() > 1)
        {
          _hasMultipleCellLevels = true;
        }
        if (inColSpan)
        {
          c.InColSpan = true;
        }
      }
      _cCol++;
      cSpan -= currentSpan;
      inColSpan = true;
    }
    cell->SetCol(Table()->EffColToCol(col));
  }

  LayoutUnit RenderTableSection::CalcRowLogicalHeight() noexcept
  {
    SetLayoutNeededForbiddenScope layoutForbiddenScope(*this);

    krys_debug_assert(!NeedsLayout());

    // We ignore the border-spacing on any non-top section as it is already included in the previous section's
    // last row position.
    LayoutUnit spacing;
    if (this == Table()->TopSection())
    {
      spacing = Table()->VBorderSpacing();
    }

    // There are no reflections (-webkit-box-reflect was dropped).
    LayoutStateMaintainer statePusher(*this, LocationOffset(),
                                      IsTransformed() || GetWritingMode().IsBlockFlipped());

    _rowPos.resize(_grid.size() + 1);
    _rowPos[0] = spacing;

    auto totalRows = static_cast<uint32>(_grid.size());

    for (uint32 r = 0; r < totalRows; r++)
    {
      _grid[r].Baseline = 0_lu;
      LayoutUnit baselineDescent;

      if (_grid[r].LogicalHeight.IsSpecified())
      {
        // Our base size is the biggest logical height from our cells' styles (excluding row spanning cells).
        _rowPos[r + 1] =
          std::max(_rowPos[r]
                     + ResolveLogicalHeightForRow(_grid[r].LogicalHeight,
                                                  _grid[r].RowRenderer->Style().UsedZoomForLength()),
                   0_lu);
      }
      else
      {
        // Non-specified lengths are ignored because the row already accounts for the cells intrinsic logical
        // height.
        _rowPos[r + 1] = std::max(_rowPos[r], 0_lu);
      }

      auto &row = _grid[r].Row;
      auto totalCols = static_cast<uint32>(row.size());

      for (uint32 c = 0; c < totalCols; c++)
      {
        auto &current = CellAt(r, c);
        for (auto *cell : current.Cells)
        {
          if (current.InColSpan && cell->RowSpan() == 1)
          {
            continue;
          }

          // FIXME: We are always adding the height of a rowspan to the last rows which doesn't match
          // other browsers. See webkit.org/b/52185 for example.
          if ((cell->RowIndex() + cell->RowSpan() - 1) != r)
          {
            // We will apply the height of the rowspan to the current row if next row is not valid.
            if ((r + 1) < totalRows)
            {
              uint32 col = 0;
              const auto *nextRowCell = &CellAt(r + 1, col);

              // We are trying to find that next row is valid or not.
              while (!nextRowCell->Cells.empty() && nextRowCell->Cells[0]->RowSpan() > 1
                     && nextRowCell->Cells[0]->RowIndex() < (r + 1))
              {
                col++;
                if (col < totalCols)
                {
                  nextRowCell = &CellAt(r + 1, col);
                }
                else
                {
                  break;
                }
              }

              // We are adding the height of the rowspan to the current row if next row is not valid.
              if (col < totalCols && !nextRowCell->Cells.empty())
              {
                continue;
              }
            }
          }

          // For row spanning cells, |r| is the last row in the span.
          auto cellStartRow = cell->RowIndex();

          if (cell->OverridingBorderBoxLogicalHeight() && !cell->IsOrthogonal())
          {
            cell->ClearIntrinsicPadding();
            cell->ClearOverridingSize();
            cell->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
            cell->LayoutIfNeeded();
          }

          auto cellLogicalHeight = cell->LogicalHeightForRowSizing();
          _rowPos[r + 1] = std::max(_rowPos[r + 1], _rowPos[cellStartRow] + cellLogicalHeight);

          // Find out the baseline. The baseline is set on the first row in a rowspan.
          if (cell->IsBaselineAligned())
          {
            auto baselinePosition = cell->CellBaselinePosition() - cell->IntrinsicPaddingBefore();
            auto borderAndComputedPaddingBefore =
              cell->BorderAndPaddingBefore() - cell->IntrinsicPaddingBefore();
            if (baselinePosition > borderAndComputedPaddingBefore)
            {
              _grid[cellStartRow].Baseline = std::max(_grid[cellStartRow].Baseline, baselinePosition);
              // The descent of a cell that spans multiple rows does not affect the height of the first row it
              // spans, so don't let it become the baseline descent applied to the rest of the row. Also we
              // don't account for the baseline descent of non-spanning cells when computing a spanning cell's
              // extent.
              LayoutUnit cellStartRowBaselineDescent;
              if (cell->RowSpan() == 1)
              {
                baselineDescent = std::max(baselineDescent, cellLogicalHeight - baselinePosition);
                cellStartRowBaselineDescent = baselineDescent;
              }
              _rowPos[cellStartRow + 1] =
                std::max(_rowPos[cellStartRow + 1],
                         _rowPos[cellStartRow] + _grid[cellStartRow].Baseline + cellStartRowBaselineDescent);
            }
          }
        }
      }

      // Add the border-spacing to our final position.
      // Use table border-spacing even in non-top sections
      spacing = Table()->VBorderSpacing();
      _rowPos[r + 1] += _grid[r].RowRenderer ? spacing : 0_lu;
      _rowPos[r + 1] = std::max(_rowPos[r + 1], _rowPos[r]);
    }

    for (size_t rowIndex = 0; rowIndex < totalRows; ++rowIndex)
    {
      if (_grid[rowIndex].RowRenderer
          && _grid[rowIndex].RowRenderer->Style().Visibility() == css::computed::Visibility::Collapse)
      {
        auto delta = _rowPos[rowIndex + 1] - _rowPos[rowIndex];
        if (delta > 0_lu)
        {
          // Reduce height of collapsed row to 0 without affecting other rows
          for (auto adjustedRowIndex = rowIndex + 1; adjustedRowIndex <= totalRows; ++adjustedRowIndex)
          {
            _rowPos[adjustedRowIndex] -= delta;
          }
        }
      }
    }

    krys_debug_assert(!NeedsLayout());

    return _rowPos[_grid.size()];
  }

  LayoutUnit RenderTableSection::CellLogicalWidthInTableDirectionIncludingColumnSpan(
    const RenderTableCell &cell, size_t startColumn, size_t numberOfColumns) const noexcept
  {
    krys_debug_assert(startColumn < numberOfColumns);

    auto endColumn = startColumn;
    auto columnSpan = cell.ColSpan();
    const auto &columns = Table()->Columns();
    while (columnSpan && endColumn < numberOfColumns)
    {
      krys_debug_assert(endColumn < columns.size());
      columnSpan -= columns[endColumn].Span;
      endColumn++;
    }

    const auto &columnPositions = Table()->ColumnPositions();
    if (startColumn >= columnPositions.size() || endColumn >= columnPositions.size())
    {
      krys_debug_assert(false);
      return {};
    }
    return columnPositions[endColumn] - columnPositions[startColumn] - Table()->HBorderSpacing();
  }

  void RenderTableSection::Layout() noexcept
  {
    krys_debug_assert(NeedsLayout());
    krys_debug_assert(!NeedsCellRecalc());
    krys_debug_assert(!Table()->NeedsSectionRecalc());

    _forceSlowPaintPathWithOverflowingCell = false;
    // AddChild may over-grow _grid but we don't want to throw away the memory too early as AddChild
    // can be called in a loop (e.g during parsing). Doing it now ensures we have a stable-enough structure.
    _grid.shrink_to_fit();

    // There are no reflections (-webkit-box-reflect was dropped).
    LayoutStateMaintainer statePusher(*this, LocationOffset(),
                                      IsTransformed() || GetWritingMode().IsBlockFlipped());
    bool paginated = LayoutContext().LayoutState()->IsPaginated();

    for (size_t rowIndex = 0; rowIndex < _grid.size(); ++rowIndex)
    {
      auto &columnList = _grid[rowIndex].Row;
      auto numberOfColumns = columnList.size();
      auto *rowRenderer = _grid[rowIndex].RowRenderer;

      // First, propagate our table layout's information to the cells. This will mark the row as needing
      // layout if there was a column logical width change.
      for (size_t startColumn = 0; startColumn < numberOfColumns; ++startColumn)
      {
        auto &currentColumn = columnList[startColumn];
        auto *cell = currentColumn.PrimaryCell();
        if (!cell || currentColumn.InColSpan)
        {
          continue;
        }

        auto cellHadSelfNeedsLayout = cell->SelfNeedsLayout();
        cell->SetCellLogicalWidth(
          CellLogicalWidthInTableDirectionIncludingColumnSpan(*cell, startColumn, numberOfColumns));
        if (!cellHadSelfNeedsLayout && cell->SelfNeedsLayout() && rowRenderer)
        {
          rowRenderer->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
        }
      }

      if (rowRenderer)
      {
        if (!rowRenderer->NeedsLayout() && paginated
            && LayoutContext().LayoutState()->PageLogicalHeightChanged())
        {
          rowRenderer->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
        }

        rowRenderer->LayoutIfNeeded();
      }
    }

    ClearNeedsLayout();
  }

  void RenderTableSection::DistributeExtraLogicalHeightToPercentRows(LayoutUnit &extraLogicalHeight,
                                                                     int32 totalPercent) noexcept
  {
    if (!totalPercent)
    {
      return;
    }

    auto totalRows = static_cast<uint32>(_grid.size());
    auto totalHeight = _rowPos[totalRows] + extraLogicalHeight;
    LayoutUnit totalLogicalHeightAdded;
    totalPercent = std::min(totalPercent, 100);
    auto rowHeight = _rowPos[1] - _rowPos[0];
    for (uint32 r = 0; r < totalRows; ++r)
    {
      if (auto percentageLogicalHeight = _grid[r].LogicalHeight.TryPercentage();
          totalPercent > 0 && percentageLogicalHeight)
      {
        auto toAdd = std::min(extraLogicalHeight,
                              LayoutUnit((totalHeight * percentageLogicalHeight->Value / 100) - rowHeight));
        // If toAdd is negative, then we don't want to shrink the row (this bug
        // affected Outlook Web Access).
        toAdd = std::max(0_lu, toAdd);
        totalLogicalHeightAdded += toAdd;
        extraLogicalHeight -= toAdd;
        totalPercent -= static_cast<int32>(percentageLogicalHeight->Value);
      }
      krys_debug_assert(totalRows >= 1);
      if (r < totalRows - 1)
      {
        rowHeight = _rowPos[r + 2] - _rowPos[r + 1];
      }
      _rowPos[r + 1] += totalLogicalHeightAdded;
    }
  }

  void RenderTableSection::DistributeExtraLogicalHeightToAutoRows(LayoutUnit &extraLogicalHeight,
                                                                  uint32 autoRowsCount) noexcept
  {
    if (!autoRowsCount)
    {
      return;
    }

    LayoutUnit totalLogicalHeightAdded;
    for (size_t r = 0; r < _grid.size(); ++r)
    {
      if (autoRowsCount > 0 && _grid[r].LogicalHeight.IsAuto())
      {
        // Recomputing |extraLogicalHeightForRow| guarantees that we properly ditribute round
        // |extraLogicalHeight|.
        auto extraLogicalHeightForRow = extraLogicalHeight / static_cast<int32>(autoRowsCount);
        totalLogicalHeightAdded += extraLogicalHeightForRow;
        extraLogicalHeight -= extraLogicalHeightForRow;
        --autoRowsCount;
      }
      _rowPos[r + 1] += totalLogicalHeightAdded;
    }
  }

  void RenderTableSection::DistributeRemainingExtraLogicalHeight(LayoutUnit &extraLogicalHeight) noexcept
  {
    auto totalRows = _grid.size();

    if (extraLogicalHeight <= 0 || !_rowPos[totalRows])
    {
      return;
    }

    // FIXME: _rowPos[totalRows] - _rowPos[0] is the total rows' size.
    auto totalRowSize = _rowPos[totalRows];
    LayoutUnit totalLogicalHeightAdded;
    auto previousRowPosition = _rowPos[0];
    for (size_t r = 0; r < totalRows; r++)
    {
      // weight with the original height
      totalLogicalHeightAdded += extraLogicalHeight * (_rowPos[r + 1] - previousRowPosition) / totalRowSize;
      previousRowPosition = _rowPos[r + 1];
      _rowPos[r + 1] += totalLogicalHeightAdded;
    }

    extraLogicalHeight -= totalLogicalHeightAdded;
  }

  LayoutUnit RenderTableSection::DistributeExtraLogicalHeightToRows(LayoutUnit extraLogicalHeight) noexcept
  {
    if (!extraLogicalHeight)
    {
      return extraLogicalHeight;
    }

    auto totalRows = static_cast<uint32>(_grid.size());
    if (!totalRows)
    {
      return extraLogicalHeight;
    }

    if (!_rowPos[totalRows] && NextSibling())
    {
      return extraLogicalHeight;
    }

    uint32 autoRowsCount = 0;
    int32 totalPercent = 0;
    for (uint32 r = 0; r < totalRows; r++)
    {
      if (_grid[r].LogicalHeight.IsAuto())
      {
        ++autoRowsCount;
      }
      else if (auto percentageLogicalHeight = _grid[r].LogicalHeight.TryPercentage())
      {
        totalPercent += static_cast<int32>(percentageLogicalHeight->Value);
      }
    }

    auto remainingExtraLogicalHeight = extraLogicalHeight;
    DistributeExtraLogicalHeightToPercentRows(remainingExtraLogicalHeight, totalPercent);
    DistributeExtraLogicalHeightToAutoRows(remainingExtraLogicalHeight, autoRowsCount);
    DistributeRemainingExtraLogicalHeight(remainingExtraLogicalHeight);
    return extraLogicalHeight - remainingExtraLogicalHeight;
  }

  void RenderTableSection::RelayoutCellIfFlexed(RenderTableCell &cell, uint32 rowIndex,
                                                LayoutUnit rowHeight) noexcept
  {
    // Force percent height children to lay themselves out again.
    // This will cause these children to grow to fill the cell.
    // FIXME: There is still more work to do here to fully match WinIE (should
    // it become necessary to do so). In quirks mode, WinIE behaves like we
    // do, but it will clip the cells that spill out of the table section. In
    // strict mode, Mozilla and WinIE both regrow the table to accommodate the
    // new height of the cell (thus letting the percentages cause growth one
    // time only). We may also not be handling row-spanning cells correctly.
    //
    // Note also the oddity where replaced elements always flex, and yet blocks/tables do
    // not necessarily flex. WinIE is crazy and inconsistent, and we can't hope to
    // match the behavior perfectly, but we'll continue to refine it as we discover new
    // bugs. :)
    bool cellChildrenFlex = false;
    bool flexAllChildren =
      cell.Style().LogicalHeight().IsFixed()
      || (!Table()->Style().LogicalHeight().IsAuto() && rowHeight != cell.LogicalHeight());

    for (auto &renderer : ChildrenOfType<RenderBox>(cell))
    {
      if (renderer.Style().LogicalHeight().IsPercentOrCalculated()
          && (flexAllChildren || ShouldFlexCellChild(cell, renderer)))
      {
        auto *renderTable = DynamicDowncast<RenderTable>(renderer);
        if (!renderTable || renderTable->HasSections())
        {
          cellChildrenFlex = true;
          break;
        }
      }
    }

    if (!cellChildrenFlex)
    {
      if (auto *percentHeightDescendants = cell.PercentHeightDescendants())
      {
        for (auto &descendant : *percentHeightDescendants)
        {
          if (flexAllChildren || ShouldFlexCellChild(cell, *descendant))
          {
            cellChildrenFlex = true;
            break;
          }
        }
      }
    }

    if (!cellChildrenFlex)
    {
      return;
    }

    cell.SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
    // Alignment within a cell is based off the calculated
    // height, which becomes irrelevant once the cell has
    // been resized based off its percentage.
    cell.SetOverridingLogicalHeightFromRowHeight(rowHeight);
    cell.LayoutIfNeeded();

    if (!cell.IsBaselineAligned())
    {
      return;
    }

    // If the baseline moved, we may have to update the data for our row. Find out the new baseline.
    auto baseline = cell.CellBaselinePosition();
    if (baseline > cell.BorderAndPaddingBefore())
    {
      _grid[rowIndex].Baseline = std::max(_grid[rowIndex].Baseline, baseline);
    }
  }

  void RenderTableSection::LayoutRows() noexcept
  {
    SetLayoutNeededForbiddenScope layoutForbiddenScope(*this);

    krys_debug_assert(!NeedsLayout());

    auto numberOfRows = _grid.size();

    // Set the width of our section now.  The rows will also be this width.
    SetLogicalWidth(Table()->ContentBoxLogicalWidth());
    _forceSlowPaintPathWithOverflowingCell = false;

    auto vspacing = Table()->VBorderSpacing();
    size_t numberOfEffectiveColumns = Table()->NumEffCols();

    LayoutStateMaintainer statePusher(*this, LocationOffset(),
                                      IsTransformed() || GetWritingMode().IsBlockFlipped());

    for (size_t rowIndex = 0; rowIndex < numberOfRows; rowIndex++)
    {
      // Set the row's x/y position and width/height.
      if (auto *rowRenderer = _grid[rowIndex].RowRenderer)
      {
        // FIXME: the x() position of the row should be table()->hBorderSpacing() so that it can
        // report the correct offsetLeft. However, that will require a lot of rebaselining of test results.
        rowRenderer->SetLogicalLocation({0_lu, _rowPos[rowIndex]});
        rowRenderer->SetLogicalWidth(LogicalWidth());

        LayoutUnit rowLogicalHeight;
        // If the row is collapsed then it has 0 height. vspacing was implicitly
        // removed earlier, when _rowPos[rowIndex+1] was set to _rowPos[rowIndex].
        auto rowHasVisibilityCollapse = [&](size_t row)
        {
          return (_grid[row].RowRenderer
                  && _grid[row].RowRenderer->Style().Visibility() == css::computed::Visibility::Collapse)
                 || Style().Visibility() == css::computed::Visibility::Collapse;
        };
        if (!rowHasVisibilityCollapse(rowIndex))
        {
          rowLogicalHeight = _rowPos[rowIndex + 1] - _rowPos[rowIndex] - vspacing;
        }
        krys_debug_assert(rowLogicalHeight >= 0);
        rowRenderer->SetLogicalHeight(rowLogicalHeight);
        rowRenderer->UpdateLayerTransform();
        rowRenderer->ClearOverflow();
        rowRenderer->AddVisualEffectOverflow();
      }

      LayoutUnit rowHeightIncreaseForPagination;

      for (size_t columnIndex = 0; columnIndex < numberOfEffectiveColumns; columnIndex++)
      {
        auto &cs = CellAt(static_cast<uint32>(rowIndex), static_cast<uint32>(columnIndex));
        auto *cell = cs.PrimaryCell();

        if (!cell || cs.InColSpan)
        {
          continue;
        }

        auto cellRowIndex = cell->RowIndex();
        auto rowHeight = _rowPos[cellRowIndex + cell->RowSpan()] - _rowPos[cellRowIndex] - vspacing;
        RelayoutCellIfFlexed(*cell, cellRowIndex, rowHeight);

        auto logicalHeightForIntrinsicPadding = !cell->IsOrthogonal()
                                                  ? rowHeight
                                                  : CellLogicalWidthInTableDirectionIncludingColumnSpan(
                                                      *cell, columnIndex, numberOfEffectiveColumns);
        if (cell->ComputeIntrinsicPadding(logicalHeightForIntrinsicPadding))
        {
          // FIXME: Changing an intrinsic padding shouldn't trigger a relayout as it only shifts the cell
          // inside the row but doesn't change the logical height.
          cell->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
        }

        auto oldCellRect = cell->FrameRect();

        SetLogicalPositionForCell(cell, static_cast<uint32>(columnIndex));

        auto *layoutState = LayoutContext().LayoutState();
        if (!cell->NeedsLayout() && layoutState->PageLogicalHeight()
            && layoutState->PageLogicalOffset(cell, cell->LogicalTop()) != cell->PageLogicalOffset())
        {
          cell->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
        }

        if (cell->IsOrthogonal())
        {
          cell->SetNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
          cell->SetOverridingBorderBoxLogicalWidth(rowHeight);
        }
        cell->LayoutIfNeeded();

        // FIXME: Make pagination work with vertical tables.
        if (layoutState->PageLogicalHeight() && cell->LogicalHeight() != rowHeight)
        {
          // FIXME: Pagination might have made us change size. For now just shrink or grow the cell to fit
          // without doing a relayout. We'll also do a basic increase of the row height to accommodate the
          // cell if it's bigger, but this isn't quite right either. It's at least stable though and won't
          // result in an infinite # of relayouts that may never stabilize.
          if (cell->LogicalHeight() > rowHeight)
          {
            rowHeightIncreaseForPagination =
              std::max(rowHeightIncreaseForPagination, cell->LogicalHeight() - rowHeight);
          }
          cell->SetLogicalHeight(rowHeight);
        }

        auto childOffset = LayoutSize(cell->Location() - oldCellRect.Location());
        if (childOffset.Width() || childOffset.Height())
        {
          View().FrameView().LayoutContext().AddLayoutDelta(childOffset);

          // If the child moved, we have to repaint it as well as any floating/positioned
          // descendants.  An exception is if we need a layout.  In this case, we know we're going to
          // repaint ourselves (and the child) anyway.
          if (!Table()->SelfNeedsLayout() && cell->CheckForRepaintDuringLayout())
          {
            cell->RepaintDuringLayoutIfMoved(oldCellRect);
          }
        }
      }
      if (rowHeightIncreaseForPagination)
      {
        for (size_t index = rowIndex + 1; index <= numberOfRows; ++index)
        {
          _rowPos[index] += rowHeightIncreaseForPagination;
        }
        for (size_t index = 0; index < numberOfEffectiveColumns; ++index)
        {
          for (auto *rowCell : CellAt(static_cast<uint32>(rowIndex), static_cast<uint32>(index)).Cells)
          {
            rowCell->SetLogicalHeight(rowCell->LogicalHeight() + rowHeightIncreaseForPagination);
          }
        }
      }
    }

    krys_debug_assert(!NeedsLayout());

    SetLogicalHeight(_rowPos[numberOfRows]);

    UpdateLayerTransform();

    ComputeOverflowFromCells(static_cast<uint32>(numberOfRows),
                             static_cast<uint32>(numberOfEffectiveColumns));
  }

  void RenderTableSection::ComputeOverflowFromCells() noexcept
  {
    auto totalRows = static_cast<uint32>(_grid.size());
    auto nEffCols = Table()->NumEffCols();
    ComputeOverflowFromCells(totalRows, nEffCols);
  }

  void RenderTableSection::ComputeOverflowFromCells(uint32 totalRows, uint32 nEffCols) noexcept
  {
    ClearOverflow();
    _overflowingCells.clear();
    uint32 totalCellsCount = nEffCols * totalRows;
    uint32 maxAllowedOverflowingCellsCount =
      totalCellsCount < MinTableSizeToUseFastPaintPathWithOverflowingCell
        ? 0
        : static_cast<uint32>(MaxAllowedOverflowingCellRatioForFastPaintPath
                              * static_cast<float>(totalCellsCount));

    // Now that our height has been determined, add in overflow from cells.
    for (uint32 r = 0; r < totalRows; r++)
    {
      for (uint32 c = 0; c < nEffCols; c++)
      {
        auto &cs = CellAt(r, c);
        auto *cell = cs.PrimaryCell();
        if (!cell || cs.InColSpan)
        {
          continue;
        }
        if (r < totalRows - 1 && cell == PrimaryCellAt(r + 1, c))
        {
          continue;
        }
        AddOverflowFromContainedBox(*cell);
        if (cell->HasVisualOverflow() && !_forceSlowPaintPathWithOverflowingCell)
        {
          _overflowingCells.insert(cell);
          if (_overflowingCells.size() > maxAllowedOverflowingCellsCount)
          {
            // We need to set _forceSlowPaintPathWithOverflowingCell only if there is a least one overflowing
            // cells as the hit testing code rely on this information.
            _forceSlowPaintPathWithOverflowingCell = true;
            // The slow path does not make any use of the overflowing cells info, don't hold on to the memory.
            _overflowingCells.clear();
          }
        }
      }
    }
  }

  LayoutUnit RenderTableSection::CalcBlockDirectionOuterBorder(BlockBorderSide side) const noexcept
  {
    auto totalCols = Table()->NumEffCols();
    if (_grid.empty() || !totalCols)
    {
      return 0_lu;
    }

    float borderWidth = 0;
    auto writingMode = Table()->GetWritingMode();

    const auto &sectionBorder = (side == BlockBorderSide::BorderBefore) ? Style().BorderBefore(writingMode)
                                                                        : Style().BorderAfter(writingMode);
    if (sectionBorder.HasHiddenStyle())
    {
      return -1_lu;
    }
    if (sectionBorder.HasVisibleStyle())
    {
      borderWidth = css::Evaluate<float>(sectionBorder.Width, Style().UsedZoomForLength());
    }

    const auto *row = (side == BlockBorderSide::BorderBefore) ? FirstRow() : LastRow();
    const auto &rowStyle = row->Style();
    const auto &rowBorder = (side == BlockBorderSide::BorderBefore) ? rowStyle.BorderBefore(writingMode)
                                                                    : rowStyle.BorderAfter(writingMode);
    if (rowBorder.HasHiddenStyle())
    {
      return -1_lu;
    }
    if (rowBorder.HasVisibleStyle())
    {
      auto rowBorderWidth = css::Evaluate<float>(rowBorder.Width, rowStyle.UsedZoomForLength());
      if (rowBorderWidth > borderWidth)
      {
        borderWidth = rowBorderWidth;
      }
    }

    bool allHidden = true;
    auto rowIndex = (side == BlockBorderSide::BorderBefore) ? 0u : static_cast<uint32>(_grid.size() - 1);
    for (uint32 c = 0; c < totalCols; c++)
    {
      const auto &current = CellAt(rowIndex, c);
      if (current.InColSpan || !current.HasCells())
      {
        continue;
      }

      // FIXME: Make this work with perpendicular and flipped cells.
      const auto &cellBorderStyle = current.PrimaryCell()->Style();
      const auto &cellBorder = (side == BlockBorderSide::BorderBefore)
                                 ? cellBorderStyle.BorderBefore(writingMode)
                                 : cellBorderStyle.BorderAfter(writingMode);

      // FIXME: Don't repeat for the same col group
      if (auto *colGroup = Table()->ColElement(c))
      {
        const auto &colGroupStyle = colGroup->Style();
        const auto &colBorder = (side == BlockBorderSide::BorderBefore)
                                  ? colGroupStyle.BorderBefore(writingMode)
                                  : colGroupStyle.BorderAfter(writingMode);
        if (colBorder.HasHiddenStyle() || cellBorder.HasHiddenStyle())
        {
          continue;
        }
        allHidden = false;
        if (colBorder.HasVisibleStyle())
        {
          auto colBorderWidth = css::Evaluate<float>(colBorder.Width, colGroupStyle.UsedZoomForLength());
          if (colBorderWidth > borderWidth)
          {
            borderWidth = colBorderWidth;
          }
        }
        if (cellBorder.HasVisibleStyle())
        {
          auto cellBorderWidth = css::Evaluate<float>(cellBorder.Width, cellBorderStyle.UsedZoomForLength());
          if (cellBorderWidth > borderWidth)
          {
            borderWidth = cellBorderWidth;
          }
        }
      }
      else
      {
        if (cellBorder.HasHiddenStyle())
        {
          continue;
        }
        allHidden = false;
        if (cellBorder.HasVisibleStyle())
        {
          auto cellBorderWidth = css::Evaluate<float>(cellBorder.Width, cellBorderStyle.UsedZoomForLength());
          if (cellBorderWidth > borderWidth)
          {
            borderWidth = cellBorderWidth;
          }
        }
      }
    }
    if (allHidden)
    {
      return -1_lu;
    }

    return CollapsedBorder::AdjustedCollapsedBorderWidth(borderWidth, GetDocument().DeviceScaleFactor(),
                                                         side == BlockBorderSide::BorderAfter);
  }

  LayoutUnit RenderTableSection::CalcInlineDirectionOuterBorder(InlineBorderSide side) const noexcept
  {
    auto totalCols = Table()->NumEffCols();
    if (_grid.empty() || !totalCols)
    {
      return 0_lu;
    }
    auto colIndex = (side == InlineBorderSide::BorderStart) ? 0u : totalCols - 1;

    float borderWidth = 0;
    auto writingMode = Table()->GetWritingMode();

    const auto &sectionBorder = (side == InlineBorderSide::BorderStart) ? Style().BorderStart(writingMode)
                                                                        : Style().BorderEnd(writingMode);
    if (sectionBorder.HasHiddenStyle())
    {
      return -1_lu;
    }
    if (sectionBorder.HasVisibleStyle())
    {
      borderWidth = css::Evaluate<float>(sectionBorder.Width, Style().UsedZoomForLength());
    }

    if (auto *colGroup = Table()->ColElement(colIndex))
    {
      const auto &colGroupStyle = colGroup->Style();
      const auto &colBorder = (side == InlineBorderSide::BorderStart) ? colGroupStyle.BorderStart(writingMode)
                                                                      : colGroupStyle.BorderEnd(writingMode);
      if (colBorder.HasHiddenStyle())
      {
        return -1_lu;
      }
      if (colBorder.HasVisibleStyle())
      {
        auto colBorderWidth = css::Evaluate<float>(colBorder.Width, colGroupStyle.UsedZoomForLength());
        if (colBorderWidth > borderWidth)
        {
          borderWidth = colBorderWidth;
        }
      }
    }

    bool allHidden = true;
    for (uint32 r = 0; r < _grid.size(); r++)
    {
      const auto &current = CellAt(r, colIndex);
      if (!current.HasCells())
      {
        continue;
      }

      // FIXME: Make this work with perpendicular and flipped cells.
      const auto &cellBorderStyle = current.PrimaryCell()->Style();
      const auto &cellBorder = (side == InlineBorderSide::BorderStart)
                                 ? cellBorderStyle.BorderStart(writingMode)
                                 : cellBorderStyle.BorderEnd(writingMode);
      const auto &rowBorderStyle = current.PrimaryCell()->Parent()->Style();
      const auto &rowBorder = (side == InlineBorderSide::BorderStart)
                                ? rowBorderStyle.BorderStart(writingMode)
                                : rowBorderStyle.BorderEnd(writingMode);
      // FIXME: Don't repeat for the same cell
      if (cellBorder.HasHiddenStyle() || rowBorder.HasHiddenStyle())
      {
        continue;
      }
      allHidden = false;
      if (cellBorder.HasVisibleStyle())
      {
        auto cellBorderWidth = css::Evaluate<float>(cellBorder.Width, cellBorderStyle.UsedZoomForLength());
        if (cellBorderWidth > borderWidth)
        {
          borderWidth = cellBorderWidth;
        }
      }
      if (rowBorder.HasVisibleStyle())
      {
        auto rowBorderWidth = css::Evaluate<float>(rowBorder.Width, rowBorderStyle.UsedZoomForLength());
        if (rowBorderWidth > borderWidth)
        {
          borderWidth = rowBorderWidth;
        }
      }
    }
    if (allHidden)
    {
      return -1_lu;
    }

    return CollapsedBorder::AdjustedCollapsedBorderWidth(borderWidth, GetDocument().DeviceScaleFactor(),
                                                         (side == InlineBorderSide::BorderStart)
                                                           ? writingMode.IsInlineFlipped()
                                                           : !writingMode.IsInlineFlipped());
  }

  void RenderTableSection::RecalcOuterBorder() noexcept
  {
    _outerBorderBefore = CalcBlockDirectionOuterBorder(BlockBorderSide::BorderBefore);
    _outerBorderAfter = CalcBlockDirectionOuterBorder(BlockBorderSide::BorderAfter);
    _outerBorderStart = CalcInlineDirectionOuterBorder(InlineBorderSide::BorderStart);
    _outerBorderEnd = CalcInlineDirectionOuterBorder(InlineBorderSide::BorderEnd);
  }

  LayoutUnit RenderTableSection::OuterBorderBottom(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsBlockTopToBottom() ? OuterBorderAfter() : OuterBorderBefore();
    }
    return writingMode.IsInlineTopToBottom() ? OuterBorderEnd() : OuterBorderStart();
  }

  LayoutUnit RenderTableSection::OuterBorderLeft(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? OuterBorderStart() : OuterBorderEnd();
    }
    return writingMode.IsBlockLeftToRight() ? OuterBorderBefore() : OuterBorderAfter();
  }

  LayoutUnit RenderTableSection::OuterBorderRight(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsInlineLeftToRight() ? OuterBorderEnd() : OuterBorderStart();
    }
    return writingMode.IsBlockLeftToRight() ? OuterBorderAfter() : OuterBorderBefore();
  }

  LayoutUnit RenderTableSection::OuterBorderTop(WritingMode writingMode) const noexcept
  {
    if (writingMode.IsHorizontal())
    {
      return writingMode.IsBlockTopToBottom() ? OuterBorderBefore() : OuterBorderAfter();
    }
    return writingMode.IsInlineTopToBottom() ? OuterBorderStart() : OuterBorderEnd();
  }

  Maybe<LayoutUnit> RenderTableSection::FirstLineBaseline() const noexcept
  {
    if (_grid.empty())
    {
      return null;
    }

    if (auto firstLineBaseline = _grid.front().Baseline)
    {
      return _rowPos.front() + firstLineBaseline;
    }

    return BaselineFromCellContentEdges(css::computed::ItemPosition::Baseline);
  }

  Maybe<LayoutUnit> RenderTableSection::LastLineBaseline() const noexcept
  {
    if (_grid.empty())
    {
      return null;
    }

    if (auto lastLineBaseline = _grid.back().Baseline)
    {
      return _rowPos[_grid.size() - 1] + lastLineBaseline;
    }

    return BaselineFromCellContentEdges(css::computed::ItemPosition::LastBaseline);
  }

  Maybe<LayoutUnit>
    RenderTableSection::BaselineFromCellContentEdges(css::computed::ItemPosition alignment) const noexcept
  {
    krys_debug_assert(alignment == css::computed::ItemPosition::Baseline
                      || alignment == css::computed::ItemPosition::LastBaseline);
    const auto &row =
      alignment == css::computed::ItemPosition::Baseline ? _grid.front().Row : _grid.back().Row;
    Maybe<LayoutUnit> result;
    for (const auto &cs : row)
    {
      const auto *cell = cs.PrimaryCell();
      // Only cells with content have a baseline
      if (cell && cell->ContentBoxLogicalHeight())
      {
        auto candidate =
          cell->LogicalTop() + cell->BorderAndPaddingBefore() + cell->ContentBoxLogicalHeight();
        result = std::max(result.value_or(candidate), candidate);
      }
    }
    return result;
  }

  void RenderTableSection::RecalcCells() noexcept
  {
    krys_debug_assert(_needsCellRecalc);
    // We reset the flag here to ensure that AddCell() works. This is safe to do because we clear the grid
    // and update its dimensions to be consistent with the table's column representation before we rebuild
    // the grid using AddCell().
    _needsCellRecalc = false;

    _cCol = 0;
    _cRow = 0;
    _grid.clear();

    for (auto *row = FirstRow(); row; row = row->NextRow())
    {
      auto insertionRow = _cRow;
      _cRow++;
      _cCol = 0;
      EnsureRows(_cRow);

      _grid[insertionRow].RowRenderer = row;
      row->SetRowIndex(insertionRow);
      SetRowLogicalHeightToRowStyleLogicalHeight(_grid[insertionRow]);

      for (auto *cell = row->FirstCell(); cell; cell = cell->NextCell())
      {
        AddCell(cell, row);
      }
    }

    _grid.shrink_to_fit();
    SetNeedsLayout();
  }

  void RenderTableSection::RemoveRedundantColumns() noexcept
  {
    auto maximumNumberOfColumns = Table()->NumEffCols();
    for (auto &rowItem : _grid)
    {
      if (rowItem.Row.size() <= maximumNumberOfColumns)
      {
        continue;
      }
      rowItem.Row.resize(maximumNumberOfColumns);
    }
  }

  // FIXME: This function could be made O(1) in certain cases (like for the non-most-constrainive cells'
  // case).
  void RenderTableSection::RowLogicalHeightChanged(uint32 rowIndex) noexcept
  {
    if (NeedsCellRecalc())
    {
      return;
    }

    SetRowLogicalHeightToRowStyleLogicalHeight(_grid[rowIndex]);

    for (auto *cell = _grid[rowIndex].RowRenderer->FirstCell(); cell; cell = cell->NextCell())
    {
      UpdateLogicalHeightForCell(_grid[rowIndex], cell);
    }
  }

  void RenderTableSection::SetNeedsCellRecalc() noexcept
  {
    _needsCellRecalc = true;

    // Clear the grid now to ensure that we don't hold onto any stale pointers (e.g. a cell renderer that is
    // being removed).
    _grid.clear();

    if (auto *table = Table())
    {
      table->SetNeedsSectionRecalc();
    }
  }

  uint32 RenderTableSection::NumColumns() const noexcept
  {
    krys_debug_assert(!_needsCellRecalc);
    uint32 result = 0;

    for (uint32 r = 0; r < _grid.size(); ++r)
    {
      for (auto c = result; c < Table()->NumEffCols(); ++c)
      {
        const auto &cell = CellAt(r, c);
        if (cell.HasCells() || cell.InColSpan)
        {
          result = c;
        }
      }
    }

    return result + 1;
  }

  const css::computed::BorderSide &RenderTableSection::BorderAdjoiningTableStart() const noexcept
  {
    return Style().BorderStart(Table()->GetWritingMode());
  }

  const css::computed::BorderSide &RenderTableSection::BorderAdjoiningTableEnd() const noexcept
  {
    return Style().BorderEnd(Table()->GetWritingMode());
  }

  const css::computed::BorderSide &
    RenderTableSection::BorderAdjoiningStartCell(KRYS_MAYBE_UNUSED const RenderTableCell &cell) const noexcept
  {
#if KRYS_DEBUG
    krys_debug_assert(cell.IsFirstOrLastCellInRow());
#endif
    return Style().BorderStart(Table()->GetWritingMode());
  }

  const css::computed::BorderSide &
    RenderTableSection::BorderAdjoiningEndCell(KRYS_MAYBE_UNUSED const RenderTableCell &cell) const noexcept
  {
#if KRYS_DEBUG
    krys_debug_assert(cell.IsFirstOrLastCellInRow());
#endif
    return Style().BorderEnd(Table()->GetWritingMode());
  }

  void RenderTableSection::AppendColumn(uint32 pos) noexcept
  {
    krys_debug_assert(!_needsCellRecalc);

    for (auto &row : _grid)
    {
      row.Row.resize(pos + 1);
    }
  }

  void RenderTableSection::SplitColumn(uint32 pos, uint32 first) noexcept
  {
    krys_debug_assert(!_needsCellRecalc);

    if (_cCol > pos)
    {
      _cCol++;
    }
    for (auto &rowStruct : _grid)
    {
      auto &r = rowStruct.Row;
      r.insert(r.begin() + pos + 1, CellStruct());
      if (r[pos].HasCells())
      {
        r[pos + 1].Cells.insert(r[pos + 1].Cells.end(), r[pos].Cells.begin(), r[pos].Cells.end());
        auto *cell = r[pos].PrimaryCell();
        krys_debug_assert(cell);
        krys_debug_assert(cell->ColSpan() >= (r[pos].InColSpan ? 1u : 0u));
        auto colleft = cell->ColSpan() - r[pos].InColSpan;
        if (first > colleft)
        {
          r[pos + 1].InColSpan = false;
        }
        else
        {
          r[pos + 1].InColSpan = first + r[pos].InColSpan;
        }
      }
      else
      {
        r[pos + 1].InColSpan = false;
      }
    }
  }

  void RenderTableSection::ClearCachedCollapsedBorders() noexcept
  {
    if (!Table()->CollapseBorders())
    {
      return;
    }
    _cellsCollapsedBorders.clear();
  }

  void RenderTableSection::RemoveCachedCollapsedBorders(const RenderTableCell &cell) noexcept
  {
    // The cell is leaving the section: it isn't painted as an overflowing cell any more.
    _overflowingCells.erase(&cell);

    if (!Table()->CollapseBorders())
    {
      return;
    }

    _cellsCollapsedBorders.erase(&cell);
  }

  void RenderTableSection::SetCachedCollapsedBorder(const RenderTableCell &cell, CollapsedBorderSide side,
                                                    const CollapsedBorder &border) noexcept
  {
    krys_debug_assert(Table()->CollapseBorders());
    krys_debug_assert(border.Width());
    _cellsCollapsedBorders[&cell][static_cast<size_t>(side)] = border;
  }

  CollapsedBorder RenderTableSection::CachedCollapsedBorder(const RenderTableCell &cell,
                                                            CollapsedBorderSide side) const noexcept
  {
    krys_debug_assert(Table()->CollapseBorders() && Table()->CollapsedBordersAreValid());

    // Only non-empty collapsed borders are in the hashmap.
    if (auto it = _cellsCollapsedBorders.find(&cell); it != _cellsCollapsedBorders.end())
    {
      if (const auto &border = it->second[static_cast<size_t>(side)])
      {
        return *border;
      }
    }
    return CollapsedBorder(css::computed::BorderSide(), Colour(), BorderPrecedence::Cell,
                           cell.Style().UsedZoomForLength());
  }

  void RenderTableSection::SetLogicalPositionForCell(RenderTableCell *cell,
                                                     uint32 effectiveColumn) const noexcept
  {
    auto oldCellLocation = cell->Location();

    auto cellLocation = LayoutPoint(0_lu, _rowPos[cell->RowIndex()]);
    auto horizontalBorderSpacing = Table()->HBorderSpacing();

    // The table's writing mode determines in which direction the rows flow.
    if (Table()->GetWritingMode().IsInlineFlipped())
    {
      cellLocation.SetX(Table()->ColumnPositions()[Table()->NumEffCols()]
                        - Table()->ColumnPositions()[Table()->ColToEffCol(cell->Col() + cell->ColSpan())]
                        + horizontalBorderSpacing);
    }
    else
    {
      cellLocation.SetX(Table()->ColumnPositions()[effectiveColumn] + horizontalBorderSpacing);
    }

    if (cell->IsOrthogonal())
    {
      cellLocation = cellLocation.TransposedPoint();
    }
    cell->SetLogicalLocation(cellLocation);
    View().FrameView().LayoutContext().AddLayoutDelta(oldCellLocation - cell->Location());
  }

  CellSpan RenderTableSection::FullTableRowSpan() const noexcept
  {
    krys_debug_assert(!_needsCellRecalc);
    return CellSpan {0, static_cast<uint32>(_grid.size())};
  }

  CellSpan RenderTableSection::FullTableColumnSpan() const noexcept
  {
    return CellSpan {0, static_cast<uint32>(Table()->Columns().size())};
  }

  void RenderTableSection::Paint(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    krys_debug_assert(!NeedsLayout());
    // avoid crashing on bugs that cause us to paint with dirty layout
    if (NeedsLayout())
    {
      return;
    }

    auto totalRows = _grid.size();
    auto totalCols = Table()->Columns().size();

    if (!totalRows || !totalCols)
    {
      return;
    }

    LayoutPoint adjustedPaintOffset = paintOffset + Location();

    PaintPhase phase = paintInfo.Phase;
    bool pushedClip = PushContentsClip(paintInfo, adjustedPaintOffset);
    PaintObject(paintInfo, adjustedPaintOffset);
    if (pushedClip)
    {
      PopContentsClip(paintInfo, phase, adjustedPaintOffset);
    }

    if ((phase == PaintPhase::Outline || phase == PaintPhase::SelfOutline)
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      PaintOutline(paintInfo, LayoutRect(adjustedPaintOffset, Size()));
    }
  }

  void RenderTableSection::PaintCell(RenderTableCell *cell, PaintInfo &paintInfo,
                                     const LayoutPoint &paintOffset) noexcept
  {
    LayoutPoint cellPoint = FlipForWritingModeForChild(*cell, paintOffset);
    PaintPhase paintPhase = paintInfo.Phase;
    auto &row = Downcast<RenderTableRow>(*cell->Parent());

    if (paintPhase == PaintPhase::BlockBackground || paintPhase == PaintPhase::ChildBlockBackground)
    {
      // We need to handle painting a stack of backgrounds.  This stack (from bottom to top) consists of
      // the column group, column, row group, row, and then the cell.

      // Column groups and columns first.
      // FIXME: Columns and column groups do not currently support opacity, and they are being painted "too
      // late" in the stack, since we have already opened a transparency layer (potentially) for the table row
      // group. Note that we deliberately ignore whether or not the cell has a layer, since these backgrounds
      // paint "behind" the cell.
      if (RenderTableCol *column = Table()->ColElement(cell->Col()))
      {
        if (RenderTableCol *columnGroup = column->EnclosingColumnGroup())
        {
          cell->PaintBackgroundsBehindCell(paintInfo, cellPoint, columnGroup, cellPoint);
        }
        cell->PaintBackgroundsBehindCell(paintInfo, cellPoint, column, cellPoint);
      }

      // Paint the row group next.
      cell->PaintBackgroundsBehindCell(paintInfo, cellPoint, this, paintOffset);

      // Paint the row next, but only if it doesn't have a layer.  If a row has a layer, it will be
      // responsible for painting the row background for the cell.
      if (!row.HasSelfPaintingLayer())
      {
        cell->PaintBackgroundsBehindCell(paintInfo, cellPoint, &row, cellPoint);
      }
    }
    if ((!cell->HasSelfPaintingLayer() && !row.HasSelfPaintingLayer()))
    {
      cell->Paint(paintInfo, cellPoint);
    }
  }

  LayoutRect RenderTableSection::LogicalRectForWritingModeAndDirection(const LayoutRect &rect) const noexcept
  {
    LayoutRect tableAlignedRect(rect);

    FlipForWritingMode(tableAlignedRect);

    if (!GetWritingMode().IsHorizontal())
    {
      tableAlignedRect = tableAlignedRect.TransposedRect();
    }

    const auto &columnPos = Table()->ColumnPositions();
    // The table's writing mode determines in which direction the rows flow.
    if (Table()->GetWritingMode().IsInlineFlipped())
    {
      tableAlignedRect.SetX(columnPos[columnPos.size() - 1] - tableAlignedRect.MaxX());
    }

    return tableAlignedRect;
  }

  CellSpan RenderTableSection::DirtiedRows(const LayoutRect &damageRect) const noexcept
  {
    if (_forceSlowPaintPathWithOverflowingCell)
    {
      return FullTableRowSpan();
    }

    CellSpan coveredRows = SpannedRows(damageRect, IncludeAllIntersectingCells);

    // To repaint the border we might need to repaint first or last row even if they are not spanned
    // themselves.
    if (coveredRows.Start >= _rowPos.size() - 1
        && _rowPos[_rowPos.size() - 1] + Table()->OuterBorderAfter() >= damageRect.Y())
    {
      --coveredRows.Start;
    }

    if (!coveredRows.End && _rowPos[0] - Table()->OuterBorderBefore() <= damageRect.MaxY())
    {
      ++coveredRows.End;
    }

    return coveredRows;
  }

  CellSpan RenderTableSection::DirtiedColumns(const LayoutRect &damageRect) const noexcept
  {
    if (_forceSlowPaintPathWithOverflowingCell)
    {
      return FullTableColumnSpan();
    }

    CellSpan coveredColumns = SpannedColumns(damageRect, IncludeAllIntersectingCells);

    const auto &columnPos = Table()->ColumnPositions();
    // To repaint the border we might need to repaint first or last column even if they are not spanned
    // themselves.
    if (coveredColumns.Start >= columnPos.size() - 1
        && columnPos[columnPos.size() - 1] + Table()->OuterBorderEnd() >= damageRect.X())
    {
      --coveredColumns.Start;
    }

    if (!coveredColumns.End && columnPos[0] - Table()->OuterBorderStart() <= damageRect.MaxX())
    {
      ++coveredColumns.End;
    }

    return coveredColumns;
  }

  CellSpan RenderTableSection::SpannedRows(
    const LayoutRect &flippedRect,
    ShouldIncludeAllIntersectingCells shouldIncludeAllIntersectionCells) const noexcept
  {
    // Find the first row that starts after rect top.
    auto nextRow = static_cast<uint32>(std::ranges::upper_bound(_rowPos, flippedRect.Y()) - _rowPos.begin());
    if (shouldIncludeAllIntersectionCells == IncludeAllIntersectingCells && nextRow
        && _rowPos[nextRow - 1] == flippedRect.Y())
    {
      --nextRow;
    }

    auto rowCount = static_cast<uint32>(_rowPos.size());
    if (nextRow == rowCount)
    {
      return CellSpan {rowCount - 1, rowCount - 1}; // After all rows.
    }

    uint32 startRow = nextRow > 0 ? nextRow - 1 : 0;

    // Find the first row that starts after rect bottom.
    uint32 endRow;
    if (_rowPos[nextRow] >= flippedRect.MaxY())
    {
      endRow = nextRow;
    }
    else
    {
      endRow = static_cast<uint32>(
        std::upper_bound(_rowPos.begin() + nextRow, _rowPos.end(), flippedRect.MaxY()) - _rowPos.begin());
      if (endRow == rowCount)
      {
        endRow = rowCount - 1;
      }
    }

    return CellSpan {startRow, endRow};
  }

  CellSpan RenderTableSection::SpannedColumns(
    const LayoutRect &flippedRect,
    ShouldIncludeAllIntersectingCells shouldIncludeAllIntersectionCells) const noexcept
  {
    const auto &columnPos = Table()->ColumnPositions();

    // Find the first column that starts after rect left.
    // lower_bound doesn't handle the edge between two cells properly as it would wrongly return the
    // cell on the logical top/left.
    // upper_bound on the other hand properly returns the cell on the logical bottom/right, which also
    // matches the behavior of other browsers.
    auto nextColumn =
      static_cast<uint32>(std::ranges::upper_bound(columnPos, flippedRect.X()) - columnPos.begin());
    if (shouldIncludeAllIntersectionCells == IncludeAllIntersectingCells && nextColumn
        && columnPos[nextColumn - 1] == flippedRect.X())
    {
      --nextColumn;
    }

    auto columnCount = static_cast<uint32>(columnPos.size());
    if (nextColumn == columnCount)
    {
      return CellSpan {columnCount - 1, columnCount - 1}; // After all columns.
    }

    uint32 startColumn = nextColumn > 0 ? nextColumn - 1 : 0;

    // Find the first column that starts after rect right.
    uint32 endColumn;
    if (columnPos[nextColumn] >= flippedRect.MaxX())
    {
      endColumn = nextColumn;
    }
    else
    {
      endColumn = static_cast<uint32>(
        std::upper_bound(columnPos.begin() + nextColumn, columnPos.end(), flippedRect.MaxX())
        - columnPos.begin());
      if (endColumn == columnCount)
      {
        endColumn = columnCount - 1;
      }
    }

    return CellSpan {startColumn, endColumn};
  }

  void RenderTableSection::PaintRowGroupBorder(const PaintInfo &paintInfo, bool antialias, LayoutRect rect,
                                               BoxSide side, css::PropertyId borderColor,
                                               css::computed::BorderStyle borderStyle,
                                               css::computed::BorderStyle tableBorderStyle) noexcept
  {
    if (tableBorderStyle == css::computed::BorderStyle::Hidden)
    {
      return;
    }
    rect.Intersect(paintInfo.Rect);
    if (rect.IsEmpty())
    {
      return;
    }
    BorderPainter::DrawLineForBoxSide(paintInfo.Context(), GetDocument(), RectF(rect), side,
                                      Style().ColorResolvingCurrentColor(borderColor), borderStyle, 0, 0,
                                      antialias);
  }

  LayoutUnit RenderTableSection::OffsetLeftForRowGroupBorder(RenderTableCell *cell,
                                                             const LayoutRect &rowGroupRect,
                                                             uint32 row) noexcept
  {
    if (Table()->GetWritingMode().IsHorizontal())
    {
      if (Table()->GetWritingMode().IsInlineLeftToRight())
      {
        return cell ? cell->X() + cell->Width() : 0_lu;
      }
      return -OuterBorderLeft(Table()->GetWritingMode());
    }
    bool isLastRow = row + 1 == _grid.size();
    return rowGroupRect.Width() - _rowPos[row + 1]
           + (isLastRow ? -OuterBorderLeft(Table()->GetWritingMode()) : 0_lu);
  }

  LayoutUnit RenderTableSection::OffsetTopForRowGroupBorder(RenderTableCell *cell, BoxSide borderSide,
                                                            uint32 row) noexcept
  {
    bool isLastRow = row + 1 == _grid.size();

    if (Table()->GetWritingMode().IsHorizontal())
    {
      return _rowPos[row]
             + (!row && borderSide == BoxSide::Right       ? -OuterBorderTop(Table()->GetWritingMode())
                : isLastRow && borderSide == BoxSide::Left ? OuterBorderTop(Table()->GetWritingMode())
                                                           : 0_lu);
    }
    if (Table()->GetWritingMode().IsInlineTopToBottom())
    {
      return (cell ? cell->Y() + cell->Height() : 0_lu)
             + (borderSide == BoxSide::Left ? OuterBorderTop(Table()->GetWritingMode()) : 0_lu);
    }
    return borderSide == BoxSide::Right ? -OuterBorderTop(Table()->GetWritingMode()) : 0_lu;
  }

  LayoutUnit RenderTableSection::VerticalRowGroupBorderHeight(RenderTableCell *cell,
                                                              const LayoutRect &rowGroupRect,
                                                              uint32 row) noexcept
  {
    bool isLastRow = row + 1 == _grid.size();

    if (Table()->GetWritingMode().IsHorizontal())
    {
      return _rowPos[row + 1] - _rowPos[row]
             + (!row        ? OuterBorderTop(Table()->GetWritingMode())
                : isLastRow ? OuterBorderBottom(Table()->GetWritingMode())
                            : 0_lu);
    }
    if (Table()->GetWritingMode().IsInlineTopToBottom())
    {
      return rowGroupRect.Height() - (cell ? cell->Y() + cell->Height() : 0_lu)
             + OuterBorderBottom(Table()->GetWritingMode());
    }
    return cell ? rowGroupRect.Height() - (cell->Y() - cell->Height()) : 0_lu;
  }

  LayoutUnit RenderTableSection::HorizontalRowGroupBorderWidth(RenderTableCell *cell,
                                                               const LayoutRect &rowGroupRect, uint32 row,
                                                               uint32 column) noexcept
  {
    if (Table()->GetWritingMode().IsHorizontal())
    {
      if (Table()->GetWritingMode().IsInlineLeftToRight())
      {
        return rowGroupRect.Width() - (cell ? cell->X() + cell->Width() : 0_lu)
               + (!column                           ? OuterBorderLeft(Table()->GetWritingMode())
                  : column == Table()->NumEffCols() ? OuterBorderRight(Table()->GetWritingMode())
                                                    : 0_lu);
      }
      return cell ? rowGroupRect.Width() - (cell->X() - cell->Width()) : 0_lu;
    }
    bool isLastRow = row + 1 == _grid.size();
    return _rowPos[row + 1] - _rowPos[row]
           + (isLastRow ? OuterBorderLeft(Table()->GetWritingMode())
              : !row    ? OuterBorderRight(Table()->GetWritingMode())
                        : 0_lu);
  }

  void RenderTableSection::PaintRowGroupBorderIfRequired(const PaintInfo &paintInfo,
                                                         const LayoutPoint &paintOffset, uint32 row,
                                                         uint32 column, BoxSide borderSide,
                                                         RenderTableCell *cell) noexcept
  {
    if (Table()->CurrentBorderValue()->Precedence() > BorderPrecedence::RowGroup)
    {
      return;
    }
    if (paintInfo.Context().PaintingDisabled())
    {
      return;
    }

    const css::ComputedStyle &sectionStyle = Style();
    bool antialias = BorderPainter::ShouldAntialiasLines(paintInfo.Context());
    LayoutRect rowGroupRect = LayoutRect(paintOffset, Size());
    rowGroupRect.MoveBy(
      -LayoutPoint(OuterBorderLeft(Table()->GetWritingMode()),
                   (borderSide == BoxSide::Right) ? 0_lu : OuterBorderTop(Table()->GetWritingMode())));

    switch (borderSide)
    {
      case BoxSide::Top:
        PaintRowGroupBorder(
          paintInfo, antialias,
          LayoutRect {paintOffset.X() + OffsetLeftForRowGroupBorder(cell, rowGroupRect, row),
                      rowGroupRect.Y(), HorizontalRowGroupBorderWidth(cell, rowGroupRect, row, column),
                      LayoutUnit {css::Evaluate<float>(sectionStyle.BorderTop().Width,
                                                       sectionStyle.UsedZoomForLength())}},
          BoxSide::Top, css::PropertyId::BorderTopColor, sectionStyle.BorderTopStyle(),
          Table()->Style().BorderTopStyle());
        break;
      case BoxSide::Bottom:
        PaintRowGroupBorder(
          paintInfo, antialias,
          LayoutRect {paintOffset.X() + OffsetLeftForRowGroupBorder(cell, rowGroupRect, row),
                      rowGroupRect.Y() + rowGroupRect.Height(),
                      HorizontalRowGroupBorderWidth(cell, rowGroupRect, row, column),
                      LayoutUnit {css::Evaluate<float>(sectionStyle.BorderBottom().Width,
                                                       sectionStyle.UsedZoomForLength())}},
          BoxSide::Bottom, css::PropertyId::BorderBottomColor, sectionStyle.BorderBottomStyle(),
          Table()->Style().BorderBottomStyle());
        break;
      case BoxSide::Left:
        PaintRowGroupBorder(paintInfo, antialias,
                            LayoutRect {rowGroupRect.X(),
                                        rowGroupRect.Y() + OffsetTopForRowGroupBorder(cell, borderSide, row),
                                        LayoutUnit {css::Evaluate<float>(sectionStyle.BorderLeft().Width,
                                                                         sectionStyle.UsedZoomForLength())},
                                        VerticalRowGroupBorderHeight(cell, rowGroupRect, row)},
                            BoxSide::Left, css::PropertyId::BorderLeftColor, sectionStyle.BorderLeftStyle(),
                            Table()->Style().BorderLeftStyle());
        break;
      case BoxSide::Right:
        PaintRowGroupBorder(paintInfo, antialias,
                            LayoutRect {rowGroupRect.X() + rowGroupRect.Width(),
                                        rowGroupRect.Y() + OffsetTopForRowGroupBorder(cell, borderSide, row),
                                        LayoutUnit {css::Evaluate<float>(sectionStyle.BorderRight().Width,
                                                                         sectionStyle.UsedZoomForLength())},
                                        VerticalRowGroupBorderHeight(cell, rowGroupRect, row)},
                            BoxSide::Right, css::PropertyId::BorderRightColor,
                            sectionStyle.BorderRightStyle(), Table()->Style().BorderRightStyle());
        break;
      default: break;
    }
  }

  KRYS_NODISCARD static BoxSide PhysicalBorderForDirection(const WritingMode writingMode,
                                                           CollapsedBorderSide side) noexcept
  {
    // FIXME: Replace this with types/methods from BoxSides.h
    switch (side)
    {
      case CollapsedBorderSide::Start:
        if (writingMode.IsHorizontal())
        {
          return writingMode.IsInlineLeftToRight() ? BoxSide::Left : BoxSide::Right;
        }
        return writingMode.IsInlineTopToBottom() ? BoxSide::Top : BoxSide::Bottom;
      case CollapsedBorderSide::End:
        if (writingMode.IsHorizontal())
        {
          return writingMode.IsInlineLeftToRight() ? BoxSide::Right : BoxSide::Left;
        }
        return writingMode.IsInlineTopToBottom() ? BoxSide::Bottom : BoxSide::Top;
      case CollapsedBorderSide::Before:
        if (writingMode.IsHorizontal())
        {
          return writingMode.IsBlockTopToBottom() ? BoxSide::Top : BoxSide::Bottom;
        }
        return writingMode.IsBlockLeftToRight() ? BoxSide::Left : BoxSide::Right;
      case CollapsedBorderSide::After:
        if (writingMode.IsHorizontal())
        {
          return writingMode.IsBlockTopToBottom() ? BoxSide::Bottom : BoxSide::Top;
        }
        return writingMode.IsBlockLeftToRight() ? BoxSide::Right : BoxSide::Left;
    }
    krys_debug_assert(false);
    return BoxSide::Left;
  }

  void RenderTableSection::PaintObject(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    auto localRepaintRect = paintInfo.Rect;
    localRepaintRect.MoveBy(-paintOffset);

    CellSpan dirtiedRows {0, 0};
    CellSpan dirtiedColumns {0, 0};

    if (localRepaintRect.Contains(FrameRect()))
    {
      dirtiedRows = FullTableRowSpan();
      dirtiedColumns = FullTableColumnSpan();
    }
    else
    {
      auto tableAlignedRect = LogicalRectForWritingModeAndDirection(localRepaintRect);
      dirtiedRows = DirtiedRows(tableAlignedRect);
      dirtiedColumns = DirtiedColumns(tableAlignedRect);
    }

    if (dirtiedColumns.Start == dirtiedColumns.End)
    {
      return;
    }

    auto paintRowOutline = [&](uint32 rowIndex, PaintPhase phase)
    {
      if (phase != PaintPhase::Outline && phase != PaintPhase::SelfOutline)
      {
        return;
      }

      auto *row = _grid[rowIndex].RowRenderer;
      if (row && !row->HasSelfPaintingLayer() && row->HasOutline())
      {
        row->PaintOutlineForRowIfNeeded(paintInfo, paintOffset);
      }
    };

    auto paintContiguousCells = [&]()
    {
      // Draw the dirty cells in the order that they appear.
      for (uint32 r = dirtiedRows.Start; r < dirtiedRows.End; r++)
      {
        paintRowOutline(r, paintInfo.Phase);

        for (uint32 c = dirtiedColumns.Start; c < dirtiedColumns.End; c++)
        {
          CellStruct &current = CellAt(r, c);
          RenderTableCell *cell = current.PrimaryCell();
          if (!cell || (r > dirtiedRows.Start && PrimaryCellAt(r - 1, c) == cell)
              || (c > dirtiedColumns.Start && PrimaryCellAt(r, c - 1) == cell))
          {
            continue;
          }
          PaintCell(cell, paintInfo, paintOffset);
        }
      }
    };

    auto paintContiguousCellsWithCollapsedBorders = [&]()
    {
      // Collapsed borders are painted from the bottom right to the top left so that precedence
      // due to cell position is respected. We need to paint one row beyond the topmost dirtied
      // row to calculate its collapsed border value.
      uint32 startRow = dirtiedRows.Start ? dirtiedRows.Start - 1 : 0;
      for (uint32 r = dirtiedRows.End; r > startRow; r--)
      {
        uint32 row = r - 1;
        bool shouldPaintRowGroupBorder = false;
        for (uint32 c = dirtiedColumns.End; c > dirtiedColumns.Start; c--)
        {
          uint32 col = c - 1;
          CellStruct &current = CellAt(row, col);
          RenderTableCell *cell = current.PrimaryCell();
          if (!cell)
          {
            if (!c)
            {
              PaintRowGroupBorderIfRequired(
                paintInfo, paintOffset, row, col,
                PhysicalBorderForDirection(Table()->GetWritingMode(), CollapsedBorderSide::Start));
            }
            else if (c == Table()->NumEffCols())
            {
              PaintRowGroupBorderIfRequired(
                paintInfo, paintOffset, row, col,
                PhysicalBorderForDirection(Table()->GetWritingMode(), CollapsedBorderSide::End));
            }

            shouldPaintRowGroupBorder = true;
            continue;
          }

          if ((row > dirtiedRows.Start && PrimaryCellAt(row - 1, col) == cell)
              || (col > dirtiedColumns.Start && PrimaryCellAt(row, col - 1) == cell))
          {
            continue;
          }

          // If we had a run of null cells paint their corresponding section of the row group's border if
          // necessary. Note that this will only happen once within a row as the null cells will always be
          // clustered together on one end of the row.
          if (shouldPaintRowGroupBorder)
          {
            if (r == _grid.size())
            {
              PaintRowGroupBorderIfRequired(
                paintInfo, paintOffset, row, col,
                PhysicalBorderForDirection(Table()->GetWritingMode(), CollapsedBorderSide::After), cell);
            }
            else if (!row && !Table()->SectionAbove(this))
            {
              PaintRowGroupBorderIfRequired(
                paintInfo, paintOffset, row, col,
                PhysicalBorderForDirection(Table()->GetWritingMode(), CollapsedBorderSide::Before), cell);
            }

            shouldPaintRowGroupBorder = false;
          }

          auto cellPoint = FlipForWritingModeForChild(*cell, paintOffset);
          cell->PaintCollapsedBorders(paintInfo, cellPoint);
        }
      }
    };

    auto paintDirtyCells = [&]()
    {
      // To make sure we properly repaint the section, we repaint all the overflowing cells that we collected.
      List<RenderTableCell *> cells;
      for (auto *overflowingCell : _overflowingCells)
      {
        cells.push_back(const_cast<RenderTableCell *>(overflowingCell));
      }

      HashSet<RenderTableCell *> spanningCells;

      for (uint32 r = dirtiedRows.Start; r < dirtiedRows.End; r++)
      {
        paintRowOutline(r, paintInfo.Phase);

        for (uint32 c = dirtiedColumns.Start; c < dirtiedColumns.End; c++)
        {
          CellStruct &current = CellAt(r, c);
          if (!current.HasCells())
          {
            continue;
          }

          for (auto *currentCell : current.Cells)
          {
            if (_overflowingCells.contains(currentCell))
            {
              continue;
            }

            if (currentCell->RowSpan() > 1 || currentCell->ColSpan() > 1)
            {
              if (!spanningCells.insert(currentCell).second)
              {
                continue;
              }
            }

            cells.push_back(currentCell);
          }
        }
      }

      // Sort the dirty cells by paint order.
      if (_overflowingCells.empty())
      {
        std::ranges::stable_sort(cells, [](const RenderTableCell *a, const RenderTableCell *b)
                                 { return a->RowIndex() < b->RowIndex(); });
      }
      else
      {
        // This comparison is used only when we have overflowing cells as we have an unsorted array to sort.
        // We thus need to sort both on rows and columns to properly repaint.
        std::ranges::sort(cells,
                          [](const RenderTableCell *a, const RenderTableCell *b)
                          {
                            if (a->RowIndex() != b->RowIndex())
                            {
                              return a->RowIndex() < b->RowIndex();
                            }
                            return a->Col() < b->Col();
                          });
      }

      if (paintInfo.Phase == PaintPhase::CollapsedTableBorders)
      {
        for (size_t i = cells.size(); i > 0; --i)
        {
          auto cellPoint = FlipForWritingModeForChild(*cells[i - 1], paintOffset);
          cells[i - 1]->PaintCollapsedBorders(paintInfo, cellPoint);
        }
      }
      else
      {
        for (auto *cell : cells)
        {
          PaintCell(cell, paintInfo, paintOffset);
        }
      }
    };

    if (!_hasMultipleCellLevels && _overflowingCells.empty())
    {
      if (paintInfo.Phase == PaintPhase::CollapsedTableBorders)
      {
        paintContiguousCellsWithCollapsedBorders();
      }
      else
      {
        paintContiguousCells();
      }
    }
    else
    {
      paintDirtyCells();
    }
  }

  bool RenderTableSection::NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                                       const HitTestLocation &locationInContainer,
                                       const LayoutPoint &accumulatedOffset, HitTestAction action) noexcept
  {
    // If we have no children then we have nothing to do.
    if (!FirstRow())
    {
      return false;
    }

    // Table sections cannot ever be hit tested.  Effectively they do not exist.
    // Just forward to our children always.
    LayoutPoint adjustedLocation = accumulatedOffset + Location();

    if (HasNonVisibleOverflow() && !locationInContainer.Intersects(OverflowClipRect(adjustedLocation)))
    {
      return false;
    }

    if (HasOverflowingCell())
    {
      for (RenderTableRow *row = LastRow(); row; row = row->PreviousRow())
      {
        // FIXME: We have to skip over inline flows, since they can show up inside table rows
        // at the moment (a demoted inline <form> for example). If we ever implement a
        // table-specific hit-test method (which we should do for performance reasons anyway),
        // then we can remove this check.
        if (!row->HasSelfPaintingLayer())
        {
          if (row->NodeAtPoint(request, result, locationInContainer, adjustedLocation, action))
          {
            return true;
          }
        }
      }
      return false;
    }

    RecalcCellsIfNeeded();

    LayoutRect hitTestRect = locationInContainer.BoundingBox();
    hitTestRect.MoveBy(-adjustedLocation);

    LayoutRect tableAlignedRect = LogicalRectForWritingModeAndDirection(hitTestRect);
    CellSpan rowSpan = SpannedRows(tableAlignedRect, DoNotIncludeAllIntersectingCells);
    CellSpan columnSpan = SpannedColumns(tableAlignedRect, DoNotIncludeAllIntersectingCells);

    // Now iterate over the spanned rows and columns.
    for (uint32 hitRow = rowSpan.Start; hitRow < rowSpan.End; ++hitRow)
    {
      for (uint32 hitColumn = columnSpan.Start; hitColumn < columnSpan.End; ++hitColumn)
      {
        CellStruct &current = CellAt(hitRow, hitColumn);

        // If the cell is empty, there's nothing to do
        if (!current.HasCells())
        {
          continue;
        }

        for (size_t i = current.Cells.size(); i;)
        {
          --i;
          RenderTableCell *cell = current.Cells[i];
          LayoutPoint cellPoint = FlipForWritingModeForChild(*cell, adjustedLocation);
          if (static_cast<RenderObject *>(cell)->NodeAtPoint(request, result, locationInContainer, cellPoint,
                                                             action))
          {
            UpdateHitTestResult(result, locationInContainer.Point() - ToLayoutSize(cellPoint));
            return true;
          }
        }
        if (!request.ResultIsElementList())
        {
          break;
        }
      }
      if (!request.ResultIsElementList())
      {
        break;
      }
    }

    return false;
  }

  void RenderTableSection::ImageChanged(WrappedImagePtr, const RectI *) noexcept
  {
    // FIXME: Examine cells and repaint only the rect the image paints in.
    if (!Parent())
    {
      return;
    }
    Repaint();
  }
}
