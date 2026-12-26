/**
 * Copyright (C) 1997 Martin Jones (mjones@kde.org)
 *           (C) 1997 Torben Weis (weis@kde.org)
 *           (C) 1998 Waldo Bastian (bastian@kde.org)
 *           (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2015 Google Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Tables/RenderTableRow.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderLayoutState.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTable.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableCell.hpp"
#include "Krystal.Web/Rendering/Tables/RenderTableSection.hpp"

namespace krys::web
{
  RenderTableRow::RenderTableRow(Element &element, css::ComputedStyle &&style) noexcept
      : RenderBox(Type::TableRow, element, krys::move(style))
  {
    SetInline(false);
    krys_debug_assert(IsRenderTableRow());
  }

  RenderTableRow::RenderTableRow(Document &document, css::ComputedStyle &&style) noexcept
      : RenderBox(Type::TableRow, document, krys::move(style))
  {
    SetInline(false);
    krys_debug_assert(IsRenderTableRow());
  }

  // Do not add any code in below destructor. Add it to willBeDestroyed() instead.
  RenderTableRow::~RenderTableRow() noexcept = default;

  RenderTableRow *RenderTableRow::NextRow() const noexcept
  {
    return Downcast<RenderTableRow>(NextSibling());
  }

  RenderTableRow *RenderTableRow::PreviousRow() const noexcept
  {
    return Downcast<RenderTableRow>(PreviousSibling());
  }

  RenderTableCell *RenderTableRow::FirstCell() const noexcept
  {
    return Downcast<RenderTableCell>(FirstChild());
  }

  RenderTableCell *RenderTableRow::LastCell() const noexcept
  {
    return Downcast<RenderTableCell>(LastChild());
  }

  RenderTable *RenderTableRow::Table() const noexcept
  {
    auto *section = Section();
    if (!section)
    {
      return nullptr;
    }
    return Downcast<RenderTable>(section->Parent());
  }

  RenderTableSection *RenderTableRow::Section() const noexcept
  {
    return Downcast<RenderTableSection>(static_cast<RenderObject *>(Parent()));
  }

  void RenderTableRow::SetRowIndex(uint32 rowIndex) noexcept
  {
    if (rowIndex > MaxRowIndex) KRYS_UNLIKELY
    {
      krys_assert_msg(false, "Too many table rows.");
    }
    _rowIndex = rowIndex;
  }

  void RenderTableRow::WillBeRemovedFromTree() noexcept
  {
    RenderBox::WillBeRemovedFromTree();

    Section()->SetNeedsCellRecalc();
  }

  static bool BorderWidthChanged(const css::ComputedStyle *oldStyle,
                                 const css::ComputedStyle *newStyle) noexcept
  {
    return oldStyle->BorderLeftWidth() != newStyle->BorderLeftWidth()
           || oldStyle->BorderTopWidth() != newStyle->BorderTopWidth()
           || oldStyle->BorderRightWidth() != newStyle->BorderRightWidth()
           || oldStyle->BorderBottomWidth() != newStyle->BorderBottomWidth();
  }

  void RenderTableRow::StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept
  {
    krys_debug_assert(Style().Display() == css::computed::Display::TableRow);

    RenderBox::StyleDidChange(diff, oldStyle);
    PropagateStyleToAnonymousChildren(StylePropagationType::AllChildren);

    if (Section() && oldStyle && Style().LogicalHeight() != oldStyle->LogicalHeight())
    {
      Section()->RowLogicalHeightChanged(RowIndex());
    }

    // If border was changed, notify table.
    if (auto *table = Table())
    {
      if (oldStyle)
      {
        table->InvalidateCollapsedBordersAfterStyleChangeIfNeeded(*oldStyle, Style());
      }

      if (oldStyle && diff == css::StyleDifferenceResult::Layout && NeedsLayout() && table->CollapseBorders()
          && BorderWidthChanged(oldStyle, &Style()))
      {
        // If the border width changes on a row, we need to make sure the cells in the row know to lay out
        // again. This only happens when borders are collapsed, since they end up affecting the border sides
        // of the cell itself.
        auto propagageNeedsLayoutOnBorderSizeChange = [&](RenderTableRow &row)
        {
          for (auto *cell = row.FirstCell(); cell; cell = cell->NextCell())
          {
            cell->SetNeedsLayoutAndPreferredWidthsUpdate();
          }
        };
        propagageNeedsLayoutOnBorderSizeChange(*this);
        if (auto *previousRow = PreviousRow())
        {
          propagageNeedsLayoutOnBorderSizeChange(*previousRow);
        }
        if (auto *nextRow = NextRow())
        {
          propagageNeedsLayoutOnBorderSizeChange(*nextRow);
        }
      }
    }
  }

  const css::computed::BorderSide &RenderTableRow::BorderAdjoiningTableStart() const noexcept
  {
    return Style().BorderStart(Table()->GetWritingMode());
  }

  const css::computed::BorderSide &RenderTableRow::BorderAdjoiningTableEnd() const noexcept
  {
    return Style().BorderEnd(Table()->GetWritingMode());
  }

  const css::computed::BorderSide &
    RenderTableRow::BorderAdjoiningStartCell(KRYS_MAYBE_UNUSED const RenderTableCell &cell) const noexcept
  {
#if KRYS_DEBUG
    krys_debug_assert(cell.IsFirstOrLastCellInRow());
#endif
    // FIXME: https://webkit.org/b/79272 - Add support for mixed directionality at the cell level.
    return Style().BorderStart(Table()->GetWritingMode());
  }

  const css::computed::BorderSide &
    RenderTableRow::BorderAdjoiningEndCell(KRYS_MAYBE_UNUSED const RenderTableCell &cell) const noexcept
  {
#if KRYS_DEBUG
    krys_debug_assert(cell.IsFirstOrLastCellInRow());
#endif
    // FIXME: https://webkit.org/b/79272 - Add support for mixed directionality at the cell level.
    return Style().BorderEnd(Table()->GetWritingMode());
  }

  void RenderTableRow::DidInsertTableCell(RenderTableCell &child, RenderObject *beforeChild) noexcept
  {
    // Generated content can result in us having a null section so make sure to null check our parent.
    if (auto *section = Section())
    {
      section->AddCell(&child, this);
      if (beforeChild || NextRow())
      {
        section->SetNeedsCellRecalc();
      }
    }

    if (auto *table = Table())
    {
      table->InvalidateCollapsedBorders();
    }
  }

  void RenderTableRow::Layout() noexcept
  {
    krys_debug_assert(NeedsLayout());

    // Table rows do not add translation.
    // There are no reflections (-webkit-box-reflect was dropped).
    LayoutStateMaintainer statePusher(*this, LayoutSize(),
                                      IsTransformed() || GetWritingMode().IsBlockFlipped());

    auto *layoutState = LayoutContext().LayoutState();
    bool paginated = layoutState->IsPaginated();

    for (auto *cell = FirstCell(); cell; cell = cell->NextCell())
    {
      if (!cell->NeedsLayout() && paginated
          && (layoutState->PageLogicalHeightChanged()
              || (layoutState->PageLogicalHeight()
                  && layoutState->PageLogicalOffset(cell, cell->LogicalTop()) != cell->PageLogicalOffset())))
      {
        cell->SetChildNeedsLayout(RenderObjectMarkingBehavior::MarkOnlyThis);
      }

      if (cell->NeedsLayout())
      {
        cell->Layout();
      }
    }

    ClearOverflow();
    AddVisualEffectOverflow();
    // We only ever need to repaint if our cells didn't, which menas that they didn't need
    // layout, so we know that our bounds didn't change. This code is just making up for
    // the fact that we did not repaint in setStyle() because we had a layout hint.
    // We cannot call repaint() because our clippedOverflowRect() is taken from the
    // parent table, and being mid-layout, that is invalid. Instead, we repaint our cells.
    if (SelfNeedsLayout() && CheckForRepaintDuringLayout())
    {
      for (RenderTableCell *cell = FirstCell(); cell; cell = cell->NextCell())
      {
        cell->Repaint();
      }
    }

    // RenderTableSection::LayoutRows will set our logical height and width later, so it calls
    // UpdateLayerTransform().
    ClearNeedsLayout();
  }

  void RenderTableRow::PaintOutlineForRowIfNeeded(PaintInfo &paintInfo,
                                                  const LayoutPoint &paintOffset) noexcept
  {
    PaintPhase paintPhase = paintInfo.Phase;
    if ((paintPhase == PaintPhase::Outline || paintPhase == PaintPhase::SelfOutline)
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      auto adjustedPaintOffset = paintOffset + Location();
      PaintOutline(paintInfo, LayoutRect(adjustedPaintOffset, Size()));
    }
  }

  void RenderTableRow::Paint(PaintInfo &paintInfo, const LayoutPoint &paintOffset) noexcept
  {
    krys_debug_assert(HasSelfPaintingLayer());

    PaintOutlineForRowIfNeeded(paintInfo, paintOffset);
    for (RenderTableCell *cell = FirstCell(); cell; cell = cell->NextCell())
    {
      // Paint the row background behind the cell.
      if (paintInfo.Phase == PaintPhase::BlockBackground
          || paintInfo.Phase == PaintPhase::ChildBlockBackground)
      {
        cell->PaintBackgroundsBehindCell(paintInfo, paintOffset, this, paintOffset);
      }
      if (!cell->HasSelfPaintingLayer())
      {
        cell->Paint(paintInfo, paintOffset);
      }
    }
  }

  bool RenderTableRow::NodeAtPoint(const HitTestRequest &request, HitTestResult &result,
                                   const HitTestLocation &locationInContainer,
                                   const LayoutPoint &accumulatedOffset, HitTestAction action) noexcept
  {
    // Table rows cannot ever be hit tested.  Effectively they do not exist.
    // Just forward to our children always.
    auto *section = Section();
    if (!section)
    {
      return false;
    }

    for (RenderTableCell *cell = LastCell(); cell; cell = cell->PreviousCell())
    {
      // FIXME: We have to skip over inline flows, since they can show up inside table rows
      // at the moment (a demoted inline <form> for example). If we ever implement a
      // table-specific hit-test method (which we should do for performance reasons anyway),
      // then we can remove this check.
      if (!cell->HasSelfPaintingLayer())
      {
        auto cellPoint = section->FlipForWritingModeForChild(*cell, accumulatedOffset);
        if (cell->NodeAtPoint(request, result, locationInContainer, cellPoint, action))
        {
          UpdateHitTestResult(result, locationInContainer.Point() - ToLayoutSize(cellPoint));
          return true;
        }
      }
    }

    return false;
  }

  LayoutRect RenderTableRow::ClippedOverflowRect(const RenderLayerModelObject *repaintContainer,
                                                 VisibleRectContext context) const noexcept
  {
    krys_debug_assert(Parent());
    // Rows and cells are in the same coordinate space. We need to both compute our overflow rect (which
    // will accommodate a row outline and any visual effects on the row itself), but we also need to add in
    // the repaint rects of cells.
    auto result = RenderBox::ClippedOverflowRect(repaintContainer, context);
    for (auto *cell = FirstCell(); cell; cell = cell->NextCell())
    {
      // Even if a cell is a repaint container, it's the row that paints the background behind it.
      // So we don't care if a cell is a repaintContainer here.
      result.UniteIfNonZero(cell->ClippedOverflowRect(repaintContainer, context));
    }
    return result;
  }

  auto RenderTableRow::RectsForRepaintingAfterLayout(const RenderLayerModelObject *repaintContainer,
                                                     RepaintOutlineBounds repaintOutlineBounds) const noexcept
    -> RepaintRects
  {
    auto rects = RepaintRects {ClippedOverflowRect(repaintContainer, VisibleRectContextForRepaint())};
    if (repaintOutlineBounds == RepaintOutlineBounds::Yes)
    {
      rects.OutlineBoundsRect = OutlineBoundsForRepaint(repaintContainer);
    }

    return rects;
  }

  void RenderTableRow::ImageChanged(WrappedImagePtr, const RectI *) noexcept
  {
    MarkNodeForLayout(dom::LayoutMark::NeedsRepaint);
    // FIXME: Examine cells and repaint only the rect the image paints in.
    if (!Parent())
    {
      return;
    }
    Repaint();
  }
}
