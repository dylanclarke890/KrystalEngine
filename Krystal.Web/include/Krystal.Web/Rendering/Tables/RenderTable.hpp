/*
 * Copyright (C) 1997 Martin Jones (mjones@kde.org)
 *           (C) 1997 Torben Weis (weis@kde.org)
 *           (C) 1998 Waldo Bastian (bastian@kde.org)
 *           (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.\
 * Copyright (C) 2016 Google Inc. All rights reserved.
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
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/Tables/CollapsedBorder.hpp"
#include "Krystal.Web/Rendering/Tables/TableLayout.hpp"

namespace krys::web
{
  class RenderTableCaption;
  class RenderTableCell;
  class RenderTableCol;
  class RenderTableSection;

  enum class SkipEmptySections : bool
  {
    No,
    Yes,
  };

  /// @brief A table: its sections, columns and captions, its column structure and its collapsed borders.
  class RenderTable : public RenderBlock
  {
    KRYS_NON_COPY_MOVABLE(RenderTable);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderTable);

  public:
    /// @brief An effective column: a run of columns that no cell starts or ends inside.
    struct ColumnStruct
    {
      uint32 Span {1};
    };

  protected:
    mutable List<LayoutUnit> _columnPos;
    mutable List<ColumnStruct> _columns;
    mutable List<WeakPtr<RenderTableCaption>> _captions;
    mutable List<WeakPtr<RenderTableCol>> _columnRenderers;

    // Keyed by address: cleared with the column renderers (InvalidateCachedColumns).
    mutable HashMap<const RenderTableCol *, uint32> _effectiveColumnIndexMap;

    mutable WeakPtr<RenderTableSection> _head;
    mutable WeakPtr<RenderTableSection> _foot;
    mutable WeakPtr<RenderTableSection> _firstBody;

    UniquePtr<TableLayout> _tableLayout;

    /// @brief The distinct collapsed borders, from the lowest precedence to the highest, painted in that
    /// order.
    List<CollapsedBorder> _collapsedBorders;
    /// @brief The collapsed border being painted, during the collapsed borders phase.
    const CollapsedBorder *_currentBorder {nullptr};
    bool _collapsedBordersValid : 1 {false};
    bool _collapsedEmptyBorderIsPresent : 1 {false};
    mutable bool _hasColElements : 1 {false};
    mutable bool _needsSectionRecalc : 1 {false};
    bool _columnLogicalWidthChanged : 1 {false};
    mutable bool _columnRenderersValid : 1 {false};
    mutable bool _hasCellColspanThatDeterminesTableWidth : 1 {false};
    // How many times layout has been repeated because a section moved in paginated layout.
    uint32 _recursiveSectionMovedWithPaginationLevel {0};

    LayoutUnit _hSpacing;
    LayoutUnit _vSpacing;
    mutable LayoutUnit _columnOffsetTop {-1};
    mutable LayoutUnit _columnOffsetHeight {-1};

  public:
    RenderTable(Type type, Element &element, css::ComputedStyle &&style) noexcept;

    RenderTable(Type type, Document &document, css::ComputedStyle &&style) noexcept;

    ~RenderTable() noexcept override;

    // Per CSS 3 writing-mode: "The first and second values of the 'border-spacing' property represent spacing
    // between columns and rows respectively, not necessarily the horizontal and vertical spacing
    // respectively".
    KRYS_NODISCARD LayoutUnit HBorderSpacing() const noexcept
    {
      return _hSpacing;
    }

    KRYS_NODISCARD LayoutUnit VBorderSpacing() const noexcept
    {
      return _vSpacing;
    }

    KRYS_NODISCARD bool CollapseBorders() const noexcept;

    KRYS_NODISCARD LayoutUnit BorderStart() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderEnd() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderBefore() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderAfter() const noexcept final;

    KRYS_NODISCARD RectEdges<LayoutUnit> BorderWidths() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderLeft() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderRight() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderTop() const noexcept final;

    KRYS_NODISCARD LayoutUnit BorderBottom() const noexcept final;

    KRYS_NODISCARD LayoutUnit OuterBorderBefore() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderAfter() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderStart() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderEnd() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderLeft() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderRight() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderTop() const noexcept;

    KRYS_NODISCARD LayoutUnit OuterBorderBottom() const noexcept;

    KRYS_NODISCARD LayoutUnit CalcBorderStart() const noexcept;

    KRYS_NODISCARD LayoutUnit CalcBorderEnd() const noexcept;

    void ForceSectionsRecalc() noexcept
    {
      SetNeedsSectionRecalc();
      RecalcSections();
    }

    KRYS_NODISCARD const List<ColumnStruct> &Columns() const noexcept
    {
      return _columns;
    }

    KRYS_NODISCARD const List<LayoutUnit> &ColumnPositions() const noexcept
    {
      return _columnPos;
    }

    void SetColumnPosition(uint32 index, LayoutUnit position) noexcept
    {
      // Note that if our horizontal border-spacing changed, our position will change but not
      // our column's width. In practice, horizontal border-spacing won't change often.
      _columnLogicalWidthChanged |= _columnPos[index] != position;
      _columnPos[index] = position;
    }

    KRYS_NODISCARD RenderTableSection *Header() const noexcept;

    KRYS_NODISCARD RenderTableSection *Footer() const noexcept;

    KRYS_NODISCARD RenderTableSection *FirstBody() const noexcept;

    /// @return The top section, or null if the table has no section.
    KRYS_NODISCARD RenderTableSection *TopSection() const noexcept;

    KRYS_NODISCARD RenderTableSection *BottomSection() const noexcept;

    /// @return The top section with rows, or null if the table has no non-empty section.
    KRYS_NODISCARD RenderTableSection *TopNonEmptySection() const noexcept;

    KRYS_NODISCARD RenderTableSection *BottomNonEmptySection() const noexcept;

    KRYS_NODISCARD uint32 LastColumnIndex() const noexcept
    {
      return NumEffCols() - 1;
    }

    void SplitColumn(uint32 position, uint32 firstSpan) noexcept;

    void AppendColumn(uint32 span) noexcept;

    KRYS_NODISCARD uint32 NumEffCols() const noexcept
    {
      return static_cast<uint32>(_columns.size());
    }

    KRYS_NODISCARD uint32 SpanOfEffCol(uint32 effCol) const noexcept
    {
      return _columns[effCol].Span;
    }

    KRYS_NODISCARD uint32 ColToEffCol(uint32 column) const noexcept
    {
      if (!_hasCellColspanThatDeterminesTableWidth)
      {
        return column;
      }

      uint32 effColumn = 0;
      auto numColumns = NumEffCols();
      for (uint32 c = 0; effColumn < numColumns && c + _columns[effColumn].Span - 1 < column; ++effColumn)
      {
        c += _columns[effColumn].Span;
      }
      return effColumn;
    }

    KRYS_NODISCARD uint32 EffColToCol(uint32 effCol) const noexcept
    {
      if (!_hasCellColspanThatDeterminesTableWidth)
      {
        return effCol;
      }

      uint32 c = 0;
      for (uint32 i = 0; i < effCol; i++)
      {
        c += _columns[i].Span;
      }
      return c;
    }

    KRYS_NODISCARD LayoutUnit BorderSpacingInRowDirection() const noexcept
    {
      if (auto effectiveColumnCount = NumEffCols())
      {
        return static_cast<int32>(effectiveColumnCount + 1) * HBorderSpacing();
      }
      return 0_lu;
    }

    // The collapsing border model dissallows paddings on table, which is why we
    // override those functions.
    // See http://www.w3.org/TR/CSS2/tables.html#collapsing-borders
    KRYS_NODISCARD LayoutUnit PaddingTop() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingBottom() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingLeft() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingRight() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingAfter() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingBefore() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingStart() const noexcept override;

    KRYS_NODISCARD LayoutUnit PaddingEnd() const noexcept override;

    KRYS_NODISCARD LayoutUnit BordersPaddingAndSpacingInRowDirection() const noexcept;

    /// @return The first column or column group.
    KRYS_NODISCARD RenderTableCol *FirstColumn() const noexcept;

    KRYS_NODISCARD RenderTableCol *ColElement(uint32 col, bool *startEdge = nullptr,
                                              bool *endEdge = nullptr) const noexcept
    {
      // The common case is to not have columns, make that case fast.
      if (!_hasColElements)
      {
        return nullptr;
      }
      return SlowColElement(col, startEdge, endEdge);
    }

    KRYS_NODISCARD bool NeedsSectionRecalc() const noexcept
    {
      return _needsSectionRecalc;
    }

    void SetNeedsSectionRecalc() noexcept;

    KRYS_NODISCARD RenderTableSection *
      SectionAbove(const RenderTableSection *section,
                   SkipEmptySections skipEmptySections = SkipEmptySections::No) const noexcept;

    KRYS_NODISCARD RenderTableSection *
      SectionBelow(const RenderTableSection *section,
                   SkipEmptySections skipEmptySections = SkipEmptySections::No) const noexcept;

    KRYS_NODISCARD RenderTableCell *CellAbove(const RenderTableCell *cell) const noexcept;

    KRYS_NODISCARD RenderTableCell *CellBelow(const RenderTableCell *cell) const noexcept;

    KRYS_NODISCARD RenderTableCell *CellBefore(const RenderTableCell *cell) const noexcept;

    KRYS_NODISCARD RenderTableCell *CellAfter(const RenderTableCell *cell) const noexcept;

    KRYS_NODISCARD bool CollapsedBordersAreValid() const noexcept
    {
      return _collapsedBordersValid;
    }

    void InvalidateCollapsedBorders(RenderTableCell *cellWithStyleChange = nullptr) noexcept;

    void InvalidateCollapsedBordersAfterStyleChangeIfNeeded(
      const css::ComputedStyle &oldStyle, const css::ComputedStyle &newStyle,
      RenderTableCell *cellWithStyleChange = nullptr) noexcept;

    void SetCollapsedEmptyBorderIsPresent() noexcept
    {
      _collapsedEmptyBorderIsPresent = true;
    }

    KRYS_NODISCARD bool HasSections() const noexcept;

    using CollapsedBorderValues = List<CollapsedBorder>;

    void Paint(PaintInfo &, const LayoutPoint &) noexcept override;

    bool NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                     const HitTestLocation &locationInContainer, const LayoutPoint &accumulatedOffset,
                     HitTestAction action) noexcept override;

    void PaintObject(PaintInfo &, const LayoutPoint &) noexcept override;

    void PaintMask(PaintInfo &, const LayoutPoint &) noexcept override;

    void PaintBoxDecorations(PaintInfo &, const LayoutPoint &) noexcept override;

    void AdjustBorderBoxRectForPainting(LayoutRect &) noexcept override;

    /// @brief The collapsed border cells paint in the current pass of the collapsed borders phase.
    KRYS_NODISCARD const CollapsedBorder *CurrentBorderValue() const noexcept
    {
      return _currentBorder;
    }

    /// @brief Collects the cells' distinct collapsed borders, sorted by precedence, if they're out of date.
    void RecalcCollapsedBorders() noexcept;

    void RecalcSectionsIfNeeded() const noexcept
    {
      if (_needsSectionRecalc)
      {
        RecalcSections();
      }
    }

    void AddCaption(RenderTableCaption &caption) noexcept;

    void RemoveCaption(RenderTableCaption &oldCaption) noexcept;

    void AddColumn(const RenderTableCol *column) noexcept;

    void InvalidateColumns() noexcept;

    KRYS_NODISCARD LayoutUnit OffsetTopForColumn(const RenderTableCol &column) const noexcept;

    KRYS_NODISCARD LayoutUnit OffsetLeftForColumn(const RenderTableCol &column) const noexcept;

    KRYS_NODISCARD LayoutUnit OffsetWidthForColumn(const RenderTableCol &column) const noexcept;

    KRYS_NODISCARD LayoutUnit OffsetHeightForColumn(const RenderTableCol &column) const noexcept;

    void WillInsertTableColumn(RenderTableCol &child, RenderObject *beforeChild) noexcept;

    void WillInsertTableSection(RenderTableSection &child, RenderObject *beforeChild) noexcept;

    KRYS_NODISCARD LayoutUnit SumCaptionsLogicalHeight() const noexcept;

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderTable";
    }

  protected:
    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept final;

    void SimplifiedNormalFlowLayout() noexcept final;

    void Layout() noexcept final;

    void MarkForPaginationRelayoutIfNeeded() noexcept final;

    void ComputeIntrinsicLogicalWidths(LayoutUnit &minWidth, LayoutUnit &maxWidth,
                                       TableIntrinsics intrinsics) const noexcept;

    void ComputeIntrinsicLogicalWidths(LayoutUnit &minWidth, LayoutUnit &maxWidth) const noexcept final;

    void ComputeIntrinsicKeywordLogicalWidths(LayoutUnit &minWidth,
                                              LayoutUnit &maxWidth) const noexcept final;

    void ComputePreferredLogicalWidths() noexcept override;

    KRYS_NODISCARD Maybe<LayoutUnit> FirstLineBaseline() const noexcept override;

    KRYS_NODISCARD Maybe<LayoutUnit> LastLineBaseline() const noexcept override;

    KRYS_NODISCARD RenderTableCol *SlowColElement(uint32 col, bool *startEdge, bool *endEdge) const noexcept;

    void UpdateColumnCache() const noexcept;

    void InvalidateCachedColumns() noexcept;

    void InvalidateCachedColumnOffsets() noexcept;

    void UpdateLogicalWidth() noexcept final;

    template <typename TSize>
    KRYS_NODISCARD LayoutUnit ConvertStyleLogicalWidthToComputedWidth(const TSize &styleLogicalWidth,
                                                                      LayoutUnit availableWidth) noexcept;

    template <typename TSize>
    KRYS_NODISCARD LayoutUnit
      ConvertStyleLogicalHeightToComputedHeight(const TSize &styleLogicalHeight) noexcept;

    KRYS_NODISCARD LayoutRect OverflowClipRect(
      const LayoutPoint &location,
      OverlayScrollbarSizeRelevancy relevancy = OverlayScrollbarSizeRelevancy::IgnoreOverlayScrollbarSize,
      PaintPhase phase = PaintPhase::BlockBackground) const noexcept final;

    KRYS_NODISCARD LayoutRect OverflowClipRectForChildLayers(
      const LayoutPoint &location, OverlayScrollbarSizeRelevancy relevancy) const noexcept override
    {
      return RenderBox::OverflowClipRect(location, relevancy);
    }

    void AddOverflowFromInFlowChildren(EnumSet<ComputeOverflowOptions> options = {}) noexcept final;

    void RecalcSections() const noexcept;

    enum class BottomCaptionLayoutPhase : bool
    {
      No,
      Yes,
    };

    void LayoutCaptions(
      BottomCaptionLayoutPhase bottomCaptionLayoutPhase = BottomCaptionLayoutPhase::No) noexcept;

    void LayoutCaption(RenderTableCaption &caption) noexcept;

    void DistributeExtraLogicalHeight(LayoutUnit extraLogicalHeight) noexcept;

    KRYS_NODISCARD uint32 EffectiveIndexOfColumn(const RenderTableCol &column) const noexcept;

    KRYS_NODISCARD bool IsHTMLTableElement() const noexcept;

    KRYS_NODISCARD bool HasCellColspanThatDeterminesTableWidth() const noexcept
    {
      for (uint32 c = 0; c < NumEffCols(); c++)
      {
        if (_columns[c].Span > 1)
        {
          return true;
        }
      }
      return false;
    }

    KRYS_NODISCARD bool ShouldResetLogicalHeightBeforeLayout() const noexcept override
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderTable)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderTable();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
