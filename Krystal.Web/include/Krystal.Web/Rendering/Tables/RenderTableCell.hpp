/*
 * Copyright (C) 1997 Martin Jones (mjones@kde.org)
 *           (C) 1997 Torben Weis (weis@kde.org)
 *           (C) 1998 Waldo Bastian (bastian@kde.org)
 *           (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003, 2004, 2005, 2006, 2007, 2009 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Css/Sizing/Computed/PreferredSize.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/Style/CollapsedBorderValue.hpp"

namespace krys::web
{
  enum class CollapsedBorderSide : uint8;
  class HTMLTableCellElement;
  class RenderTable;
  class RenderTableCol;
  class RenderTableRow;
  class RenderTableSection;

  enum class IncludeBorderColor : bool
  {
    No,
    Yes,
  };

  /// @brief A table cell: its place in the grid, its spans, its collapsed borders and its layout.
  class RenderTableCell final : public RenderBlockFlow
  {
    KRYS_NON_COPY_MOVABLE(RenderTableCell);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderTableCell);

  public:
    /// @brief The cell's frame rect relative to its row: cells are positioned relative to their section.
    KRYS_NODISCARD LayoutRect FrameRectForStickyPositioning() const noexcept override;

    // These is limited by the size of RenderTableCell::_column bitfield.
    constexpr static uint32 UnsetColumnIndex = 0x1FFFFFF;
    constexpr static uint32 MaxColumnIndex = 0x1FFFFFE; // 33554430

  private:
    uint32 _column : 25 {UnsetColumnIndex};
    uint32 _cellWidthChanged : 1 {false};
    uint32 _hasColSpan : 1 {false};
    uint32 _hasRowSpan : 1 {false};
    mutable uint32 _hasEmptyCollapsedBeforeBorder : 1 {false};
    mutable uint32 _hasEmptyCollapsedAfterBorder : 1 {false};
    mutable uint32 _hasEmptyCollapsedStartBorder : 1 {false};
    mutable uint32 _hasEmptyCollapsedEndBorder : 1 {false};
    bool _isComputingPreferredSize {false};
    LayoutUnit _intrinsicPaddingBefore {0};
    LayoutUnit _intrinsicPaddingAfter {0};
    mutable Maybe<LayoutUnit> _orthogonalCellContentIntrinsicHeight;

  public:
    RenderTableCell(Element &element, RenderStyle &&style) noexcept;

    RenderTableCell(Document &document, RenderStyle &&style) noexcept;

    ~RenderTableCell() noexcept override;

    KRYS_NODISCARD uint32 ColSpan() const noexcept
    {
      if (!_hasColSpan)
      {
        return 1;
      }
      return ParseColSpanFromDOM();
    }

    KRYS_NODISCARD uint32 RowSpan() const noexcept
    {
      if (!_hasRowSpan)
      {
        return 1;
      }
      return ParseRowSpanFromDOM();
    }

    /// @brief Called when the element's colspan or rowspan changes.
    void ColSpanOrRowSpanChanged() noexcept;

    void SetCol(uint32 column) noexcept
    {
      if (column > MaxColumnIndex) KRYS_UNLIKELY
      {
        column = MaxColumnIndex;
      }
      _column = column;
    }

    KRYS_NODISCARD uint32 Col() const noexcept
    {
      krys_debug_assert(_column != UnsetColumnIndex);
      return _column;
    }

    KRYS_NODISCARD RenderTableCell *NextCell() const noexcept;

    KRYS_NODISCARD RenderTableCell *PreviousCell() const noexcept;

    KRYS_NODISCARD RenderTableRow *Row() const noexcept;

    KRYS_NODISCARD RenderTableSection *Section() const noexcept;

    KRYS_NODISCARD RenderTable *Table() const noexcept;

    KRYS_NODISCARD uint32 RowIndex() const noexcept;

    KRYS_NODISCARD Pair<css::computed::PreferredSize, css::ZoomFactor>
      StyleOrColLogicalWidth() const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalHeightForRowSizing() const noexcept;

    KRYS_NODISCARD LayoutUnit MinLogicalWidthForColumnSizing() noexcept;

    KRYS_NODISCARD LayoutUnit MaxLogicalWidthForColumnSizing() noexcept;

    void SetCellLogicalWidth(LayoutUnit logicalWidthInTableDirection) noexcept;

    KRYS_NODISCARD RectEdges<LayoutUnit> BorderWidths() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderLeft() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderRight() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderTop() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderBottom() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderStart() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderEnd() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderBefore() const noexcept override;

    KRYS_NODISCARD LayoutUnit BorderAfter() const noexcept override;

    KRYS_NODISCARD LayoutSize
      OffsetFromContainer(const RenderElement &container, const LayoutPoint &point,
                          bool *offsetDependsOnPoint = nullptr) const noexcept override;

    void Layout() noexcept override;

    KRYS_NODISCARD LayoutUnit CellBaselinePosition() const noexcept;

    KRYS_NODISCARD bool IsBaselineAligned() const noexcept;

    bool ComputeIntrinsicPadding(LayoutUnit heightConstraint) noexcept;

    void ClearIntrinsicPadding() noexcept
    {
      SetIntrinsicPadding(0_lu, 0_lu);
    }

    KRYS_NODISCARD LayoutUnit IntrinsicPaddingBefore() const noexcept
    {
      return _intrinsicPaddingBefore;
    }

    KRYS_NODISCARD LayoutUnit IntrinsicPaddingAfter() const noexcept
    {
      return _intrinsicPaddingAfter;
    }

    KRYS_NODISCARD RectEdges<LayoutUnit> Padding() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingTop() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingBottom() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingLeft() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingRight() const noexcept override;

    // FIXME: For now we just assume the cell has the same block flow direction as the table. It's likely
    // we'll create an extra anonymous RenderBlock to handle mixing directionality anyway, in which case we
    // can lock the block flow directionality of the cells to the table's directionality.
    KRYS_NODISCARD LayoutUnit PaddingBefore() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingAfter() const noexcept override;

    void SetOverridingLogicalHeightFromRowHeight(LayoutUnit rowHeight) noexcept;

    void ScrollbarsChanged(bool horizontalScrollbarChanged, bool verticalScrollbarChanged) noexcept override;

    KRYS_NODISCARD bool CellWidthChanged() const noexcept
    {
      return _cellWidthChanged;
    }

    void SetCellWidthChanged(bool b = true) noexcept
    {
      _cellWidthChanged = b;
    }

    /// @brief The table's writing mode, which table layout always uses.
    KRYS_NODISCARD WritingMode TableWritingMode() const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &BorderAdjoiningTableStart() const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &BorderAdjoiningTableEnd() const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &
      BorderAdjoiningCellBefore(const RenderTableCell &cell) const noexcept;

    KRYS_NODISCARD const css::computed::BorderSide &
      BorderAdjoiningCellAfter(const RenderTableCell &cell) const noexcept;

#if KRYS_DEBUG
    KRYS_NODISCARD bool IsFirstOrLastCellInRow() const noexcept;
#endif

    void InvalidateHasEmptyCollapsedBorders() noexcept
    {
      _hasEmptyCollapsedBeforeBorder = false;
      _hasEmptyCollapsedAfterBorder = false;
      _hasEmptyCollapsedStartBorder = false;
      _hasEmptyCollapsedEndBorder = false;
    }

    void SetHasEmptyCollapsedBorder(CollapsedBorderSide side, bool empty) const noexcept;

    KRYS_NODISCARD bool IsOrthogonal() const noexcept;

    KRYS_NODISCARD bool IsComputingPreferredSize() const noexcept
    {
      return _isComputingPreferredSize;
    }

    KRYS_NODISCARD CollapsedBorderValue
      CollapsedStartBorder(IncludeBorderColor includeColor = IncludeBorderColor::Yes) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      CollapsedEndBorder(IncludeBorderColor includeColor = IncludeBorderColor::Yes) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      CollapsedBeforeBorder(IncludeBorderColor includeColor = IncludeBorderColor::Yes) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      CollapsedAfterBorder(IncludeBorderColor includeColor = IncludeBorderColor::Yes) const noexcept;

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return (IsAnonymous() || IsPseudoElement()) ? u8"RenderTableCell (anonymous)" : u8"RenderTableCell";
    }

    void Paint(PaintInfo &, const LayoutPoint &) noexcept override;

    /// @brief Paints the cell's sides whose collapsed border is the table's current one.
    void PaintCollapsedBorders(PaintInfo &, const LayoutPoint &) noexcept;

    /// @brief Paints @p backgroundObject's background (the cell's, or its row's, row group's, column's or
    /// column group's) behind the cell.
    void PaintBackgroundsBehindCell(PaintInfo &, LayoutPoint paintOffset, RenderBox *backgroundObject,
                                    LayoutPoint backgroundPaintOffset) noexcept;

    void PaintBoxDecorations(PaintInfo &, const LayoutPoint &) noexcept override;

    /// @brief Adds the cell's collapsed borders not yet in @p borderValues.
    void CollectBorderValues(List<CollapsedBorderValue> &borderValues) const noexcept;

    /// @brief Sorts @p borderValues from the lowest precedence to the highest.
    static void SortBorderValues(List<CollapsedBorderValue> &borderValues) noexcept;

    KRYS_NODISCARD Maybe<RepaintRects>
      ComputeVisibleRectsInContainer(const RepaintRects &rects, const RenderLayerModelObject *container,
                                     VisibleRectContext context) const noexcept override;

  protected:
    KRYS_NODISCARD LogicalExtentComputedValues
      ComputeLogicalHeight(LayoutUnit logicalHeight, LayoutUnit logicalTop) const noexcept override;

    KRYS_NODISCARD RepaintRects
      LocalRectsForRepaint(RepaintOutlineBounds repaintOutlineBounds) const noexcept override;

  private:
    void StyleDidChange(css::StyleDifference diff, const RenderStyle *oldStyle) noexcept override;

    void ComputePreferredLogicalWidths() noexcept override;

    void WillBeRemovedFromTree() noexcept override;

    void UpdateLogicalWidth() noexcept override;

    KRYS_NODISCARD LayoutUnit BorderHalfLeft(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfRight(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfTop(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfBottom(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfStart(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfEnd(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfBefore(bool outer) const noexcept;

    KRYS_NODISCARD LayoutUnit BorderHalfAfter(bool outer) const noexcept;

    void SetIntrinsicPaddingBefore(LayoutUnit p) noexcept
    {
      _intrinsicPaddingBefore = p;
    }

    void SetIntrinsicPaddingAfter(LayoutUnit p) noexcept
    {
      _intrinsicPaddingAfter = p;
    }

    void SetIntrinsicPadding(LayoutUnit before, LayoutUnit after) noexcept
    {
      SetIntrinsicPaddingBefore(before);
      SetIntrinsicPaddingAfter(after);
    }

    KRYS_NODISCARD bool HasStartBorderAdjoiningTable() const noexcept;

    KRYS_NODISCARD bool HasEndBorderAdjoiningTable() const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      ComputeCollapsedStartBorder(IncludeBorderColor includeColor) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      ComputeCollapsedEndBorder(IncludeBorderColor includeColor) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      ComputeCollapsedBeforeBorder(IncludeBorderColor includeColor) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue
      ComputeCollapsedAfterBorder(IncludeBorderColor includeColor) const noexcept;

    KRYS_NODISCARD css::computed::PreferredSize
      LogicalWidthFromColumns(RenderTableCol *firstColForThisCell,
                              const css::computed::PreferredSize &widthFromStyle) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue EmptyBorder() const noexcept;

    KRYS_NODISCARD CollapsedBorderValue CachedCollapsedLeftBorder(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue CachedCollapsedRightBorder(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue CachedCollapsedTopBorder(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD CollapsedBorderValue CachedCollapsedBottomBorder(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const HTMLTableCellElement *TableCellElement() const noexcept;

    void UpdateColAndRowSpanFlags() noexcept;

    KRYS_NODISCARD uint32 ParseRowSpanFromDOM() const noexcept;

    KRYS_NODISCARD uint32 ParseColSpanFromDOM() const noexcept;

    KRYS_NODISCARD bool HasLineIfEmpty() const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderTableCell)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderTableCell();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
