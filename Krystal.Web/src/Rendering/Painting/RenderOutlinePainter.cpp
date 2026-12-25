/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2005 Allan Sandfeld Jensen (kde@carewolf.com)
 *           (C) 2005, 2006 Samuel Weinig (sam.weinig@gmail.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010 Google Inc. All rights reserved.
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
 *
 */

#include "Krystal.Web/Rendering/Painting/RenderOutlinePainter.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorInlineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Painting/Boxes/OutlinePainter.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGModelObject.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD float DeviceScaleFactor(const RenderElement &renderer) noexcept
    {
      return renderer.GetDocument().DeviceScaleFactor();
    }

    void AppendIfNotEmpty(List<LayoutRect> &rects, LayoutRect rect) noexcept
    {
      if (rect.IsEmpty())
      {
        return;
      }
      rects.push_back(rect);
    }
  }

  RenderOutlinePainter::RenderOutlinePainter(const PaintInfo &paintInfo) noexcept : _paintInfo(paintInfo)
  {
  }

  List<LayoutRect>
    RenderOutlinePainter::CollectFocusRingRects(const RenderElement &renderer,
                                                const LayoutPoint &additionalOffset,
                                                const RenderLayerModelObject *paintContainer) noexcept
  {
    List<LayoutRect> rects;
    CollectFocusRingRects(renderer, rects, additionalOffset, paintContainer);
    return rects;
  }

  void RenderOutlinePainter::PaintOutline(const RenderElement &renderer,
                                          const LayoutRect &paintRect) const noexcept
  {
    krys_debug_assert(renderer.HasOutline());

    const auto &styleToUse = renderer.Style();
    auto &theme = RenderTheme::Singleton();
    auto hasThemedFocusRing = theme.SupportsFocusRing(styleToUse);

    // Only paint the focus ring by hand if the theme isn't able to draw it.
    if (styleToUse.OutlineStyle() == css::computed::OutlineStyle::Auto && !hasThemedFocusRing)
    {
      LayoutRect paintRectToUse {paintRect};
      if (auto *box = DynamicDowncast<RenderBox>(renderer))
      {
        paintRectToUse = theme.AdjustedPaintRect(*box, paintRectToUse);
      }
      auto focusRingRects =
        CollectFocusRingRects(renderer, paintRectToUse.Location(), _paintInfo.PaintContainer);

      PaintFocusRing(renderer, focusRingRects);
      return;
    }

    OutlinePainter::PaintOutline(_paintInfo.Context(), DeviceScaleFactor(renderer), styleToUse, paintRect);
  }

  void RenderOutlinePainter::PaintOutline(const RenderInline &renderer,
                                          const LayoutPoint &paintOffset) const noexcept
  {
    krys_debug_assert(renderer.HasOutline());

    const auto &styleToUse = renderer.Style();

    if (styleToUse.OutlineStyle() == css::computed::OutlineStyle::Auto)
    {
      auto focusRingRects = CollectFocusRingRects(renderer, paintOffset, _paintInfo.PaintContainer);

      PaintFocusRing(renderer, focusRingRects);
      return;
    }

    if (_paintInfo.Context().PaintingDisabled() || !css::computed::HasOutline(styleToUse))
    {
      return;
    }

    if (!renderer.ContainingBlock())
    {
      krys_debug_assert(false);
      return;
    }

    auto isHorizontalWritingMode = renderer.IsHorizontalWritingMode();
    const auto &containingBlock = *renderer.ContainingBlock();
    auto isFlipped = containingBlock.GetWritingMode().IsBlockFlipped();
    List<LayoutRect> rects;
    for (auto box = inline_iterator::LineLeftmostInlineBoxFor(renderer); box;
         box.TraverseInlineBoxLineRightward())
    {
      auto lineBox = box->GetLineBox();
      // A line of its own for a block breaks the outline in two: it doesn't go around the block.
      if (lineBox->BlockLevelBox())
      {
        if (!rects.empty())
        {
          PaintOutlineWithLineRects(renderer, paintOffset, rects);
          rects.clear();
        }
        continue;
      }
      auto logicalTop = std::max(lineBox->ContentLogicalTop(), box->LogicalTop());
      auto logicalBottom = std::min(lineBox->ContentLogicalBottom(), box->LogicalBottom());
      auto enclosingVisualRect = RectF {box->LogicalLeftIgnoringInlineDirection(), logicalTop,
                                        box->LogicalWidth(), logicalBottom - logicalTop};

      if (!isHorizontalWritingMode)
      {
        enclosingVisualRect = enclosingVisualRect.TransposedRect();
      }

      if (isFlipped)
      {
        containingBlock.FlipForWritingMode(enclosingVisualRect);
      }

      rects.emplace_back(enclosingVisualRect);
    }
    PaintOutlineWithLineRects(renderer, paintOffset, rects);
  }

  void RenderOutlinePainter::PaintOutlineWithLineRects(const RenderInline &renderer,
                                                       const LayoutPoint &paintOffset,
                                                       const List<LayoutRect> &lineRects) const noexcept
  {
    if (lineRects.size() == 1)
    {
      auto adjustedPaintRect = lineRects[0];
      adjustedPaintRect.MoveBy(paintOffset);
      PaintOutline(static_cast<const RenderElement &>(renderer), adjustedPaintRect);
      return;
    }
    auto movedRects = lineRects;
    for (auto &rect : movedRects)
    {
      rect.MoveBy(paintOffset);
    }
    OutlinePainter::PaintOutlineWithLineRects(_paintInfo.Context(), DeviceScaleFactor(renderer),
                                              renderer.Style(), movedRects);
  }

  void RenderOutlinePainter::PaintFocusRing(const RenderElement &renderer,
                                            const List<LayoutRect> &focusRingRects) const noexcept
  {
    OutlinePainter::PaintFocusRing(_paintInfo.Context(), DeviceScaleFactor(renderer), renderer.Style(),
                                   focusRingRects);
  }

  void RenderOutlinePainter::CollectFocusRingRects(const RenderElement &renderer, List<LayoutRect> &rects,
                                                   const LayoutPoint &additionalOffset,
                                                   const RenderLayerModelObject *paintContainer) noexcept
  {
    if (const auto *svgRenderer = DynamicDowncast<LegacyRenderSVGModelObject>(renderer))
    {
      svgRenderer->AddFocusRingRects(rects, additionalOffset, paintContainer);
      return;
    }
    if (const auto *renderInline = DynamicDowncast<RenderInline>(renderer))
    {
      CollectFocusRingRectsForInline(*renderInline, rects, additionalOffset, paintContainer);
      return;
    }
    if (const auto *listBox = DynamicDowncast<RenderListBox>(renderer))
    {
      if (CollectFocusRingRectsForListBox(*listBox, rects, additionalOffset, paintContainer))
      {
        return;
      }
    }
    if (const auto *block = DynamicDowncast<RenderBlock>(renderer))
    {
      if (CollectFocusRingRectsForBlock(*block, rects, additionalOffset, paintContainer))
      {
        return;
      }
    }
    if (const auto *box = DynamicDowncast<RenderBox>(renderer))
    {
      AppendIfNotEmpty(rects, {additionalOffset, box->Size()});
    }
  }

  void RenderOutlinePainter::CollectFocusRingRectsForInline(
    const RenderInline &renderer, List<LayoutRect> &rects, const LayoutPoint &additionalOffset,
    const RenderLayerModelObject *paintContainer) noexcept
  {
    renderer.CollectLineBoxRects(rects, additionalOffset);

    for (const auto &child : ChildrenOfType<RenderBoxModelObject>(renderer))
    {
      if (child.IsRenderListMarker())
      {
        continue;
      }
      PointF pos(additionalOffset);
      // FIXME: This doesn't work correctly with transforms.
      if (child.HasLayer())
      {
        pos = child.LocalToContainerPoint(PointF(), paintContainer);
      }
      else if (const auto *box = DynamicDowncast<RenderBox>(child))
      {
        pos.Move(box->LocationOffset());
      }
      CollectFocusRingRects(child, rects, FlooredPointI(pos), paintContainer);
    }

    // There are no continuations: blocks in inlines are laid out in the inline's lines.
  }

  void RenderOutlinePainter::CollectFocusRingRectsForInlineChildren(
    const RenderBlockFlow &renderer, List<LayoutRect> &rects, const LayoutPoint &additionalOffset,
    const RenderLayerModelObject *paintContainer) noexcept
  {
    krys_debug_assert(renderer.ChildrenInline());

    bool hasBlockContent = false;

    for (auto box = inline_iterator::FirstRootInlineBoxFor(renderer); box;
         box.TraverseInlineBoxLineRightward())
    {
      auto lineBox = box->GetLineBox();
      if (lineBox->HasBlockContent())
      {
        hasBlockContent = true;
        continue;
      }
      // FIXME: This is mixing physical and logical coordinates.
      auto unflippedVisualRect = box->VisualRectIgnoringBlockDirection();
      auto top = std::max(lineBox->ContentLogicalTop(), unflippedVisualRect.Y());
      auto bottom = std::min(lineBox->ContentLogicalBottom(), unflippedVisualRect.MaxY());
      auto rect = LayoutRect {LayoutUnit {additionalOffset.X() + unflippedVisualRect.X()},
                              LayoutUnit {additionalOffset.Y() + top},
                              LayoutUnit {unflippedVisualRect.Width()}, LayoutUnit {bottom - top}};
      AppendIfNotEmpty(rects, krys::move(rect));
    }

    if (hasBlockContent)
    {
      for (auto line = inline_iterator::FirstLineBoxFor(renderer); line; line.TraverseNext())
      {
        auto blockLevelBox = line->BlockLevelBox();
        if (!blockLevelBox)
        {
          continue;
        }
        const auto &renderBox = Downcast<RenderBox>(blockLevelBox->Renderer());
        CollectFocusRingRectsForChildBox(renderBox, rects, additionalOffset, paintContainer);
      }
    }
  }

  bool RenderOutlinePainter::CollectFocusRingRectsForListBox(const RenderListBox &renderer,
                                                             List<LayoutRect> &rects,
                                                             const LayoutPoint &additionalOffset,
                                                             const RenderLayerModelObject *) noexcept
  {
    auto &selectElement = renderer.SelectElement();
    if (!selectElement.AllowsNonContiguousSelection())
    {
      return false;
    }

    // Focus the last selected item.
    int32 selectedItem = selectElement.ActiveSelectionEndListIndex();
    if (selectedItem >= 0)
    {
      rects.emplace_back(SnappedRectI(renderer.ItemBoundingBoxRect(additionalOffset, selectedItem)));
      return true;
    }

    // No selected items, find the first non-disabled item.
    int32 indexOfFirstEnabledOption = 0;
    for (auto &item : selectElement.ListItems())
    {
      if (Is<HTMLOptionElement>(item.get()) && !item->IsDisabledFormControl())
      {
        selectElement.SetActiveSelectionEndIndex(indexOfFirstEnabledOption);
        rects.push_back(renderer.ItemBoundingBoxRect(additionalOffset, indexOfFirstEnabledOption));
        return true;
      }
      ++indexOfFirstEnabledOption;
    }
    return true;
  }

  bool
    RenderOutlinePainter::CollectFocusRingRectsForBlock(const RenderBlock &renderer, List<LayoutRect> &rects,
                                                        const LayoutPoint &additionalOffset,
                                                        const RenderLayerModelObject *paintContainer) noexcept
  {
    if (renderer.IsRenderTextControl())
    {
      return false;
    }

    // For blocks inside inlines, we include margins so that we run right up to the inline boxes
    // above and below us (thus getting merged with them to form a single irregular shape).
    if (renderer.Width() && renderer.Height())
    {
      rects.emplace_back(additionalOffset, renderer.Size());
    }

    if (!renderer.HasNonVisibleOverflow() && !renderer.HasControlClip())
    {
      if (renderer.ChildrenInline() && Is<RenderBlockFlow>(renderer))
      {
        CollectFocusRingRectsForInlineChildren(Downcast<RenderBlockFlow>(renderer), rects, additionalOffset,
                                               paintContainer);
      }

      for (const auto &box : ChildrenOfType<RenderBox>(renderer))
      {
        CollectFocusRingRectsForChildBox(box, rects, additionalOffset, paintContainer);
      }
    }

    return true;
  }

  void RenderOutlinePainter::CollectFocusRingRectsForChildBox(
    const RenderBox &box, List<LayoutRect> &rects, const LayoutPoint &additionalOffset,
    const RenderLayerModelObject *paintContainer) noexcept
  {
    if (box.IsRenderListMarker() || box.IsOutOfFlowPositioned())
    {
      return;
    }

    PointF pos;
    // FIXME: This doesn't work correctly with transforms.
    if (box.Layer())
    {
      pos = box.LocalToContainerPoint(PointF(), paintContainer);
    }
    else
    {
      pos = PointF((additionalOffset.X() + box.X()).ToFloat(), (additionalOffset.Y() + box.Y()).ToFloat());
    }
    CollectFocusRingRects(box, rects, FlooredLayoutPoint(pos), paintContainer);
  }
}
