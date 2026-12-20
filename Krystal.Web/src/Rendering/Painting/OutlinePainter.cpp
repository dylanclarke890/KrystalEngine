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

#include "Krystal.Web/Rendering/Painting/OutlinePainter.hpp"
#include "Krystal.Maths/Geometry/PointGraph.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorInlineBox.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorLineBox.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Painting/BorderPainter.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderInline.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGModelObject.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD float DeviceScaleFactor(const RenderElement &renderer) noexcept
    {
      return renderer.GetDocument().DeviceScaleFactor();
    }

    // `outline-style: auto` is drawn in the outline colour, as on platforms other than Cocoa, GTK and WPE
    // (usePlatformFocusRingColorForOutlineStyleAuto is false), and shrink-wrapped around rounded boxes, as on
    // Cocoa, GTK and WPE (useShrinkWrappedFocusRingForOutlineStyleAuto is true).
    void DrawFocusRing(GraphicsContext &context, const Path &path, const css::ComputedStyle &style,
                       const Colour &color) noexcept
    {
      context.DrawFocusRing(path, css::ToUsed<float>(style.OutlineWidth(), style.UsedZoomForLength()), color);
    }

    void DrawFocusRing(GraphicsContext &context, const List<RectF> &rects, const css::ComputedStyle &style,
                       const Colour &color) noexcept
    {
      context.DrawFocusRing(rects, css::ToUsed<float>(style.OutlineOffset(), style.UsedZoomForLength()),
                            css::ToUsed<float>(style.OutlineWidth(), style.UsedZoomForLength()), color);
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

  OutlinePainter::OutlinePainter(const PaintInfo &paintInfo) noexcept : _paintInfo(paintInfo)
  {
  }

  void OutlinePainter::PaintOutline(const RenderElement &renderer, const LayoutRect &paintRect) const noexcept
  {
    krys_debug_assert(renderer.HasOutline());

    const auto &styleToUse = renderer.Style();
    auto &theme = RenderTheme::Singleton();
    auto hasThemedFocusRing = theme.SupportsFocusRing(renderer, styleToUse);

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

    PaintOutline(_paintInfo.Context(), DeviceScaleFactor(renderer), styleToUse, paintRect);
  }

  void OutlinePainter::PaintOutline(GraphicsContext &context, float deviceScaleFactor,
                                    const css::ComputedStyle &styleToUse,
                                    const LayoutRect &paintRect) noexcept
  {
    auto borderStyle = ToBorderStyle(styleToUse.OutlineStyle());
    if (!borderStyle || *borderStyle == css::computed::BorderStyle::None)
    {
      return;
    }

    auto outlineWidth = css::ToUsed<LayoutUnit>(styleToUse.OutlineWidth(), styleToUse.UsedZoomForLength());
    auto outlineOffset = css::ToUsed<LayoutUnit>(styleToUse.OutlineOffset(), styleToUse.UsedZoomForLength());

    auto outerRect = paintRect;
    outerRect.Inflate(outlineOffset + outlineWidth);
    // FIXME: This prevents outlines from painting inside the object http://webkit.org/b/12042.
    if (outerRect.IsEmpty())
    {
      return;
    }

    auto hasBorderRadius = css::computed::HasBorderRadius(styleToUse);
    auto closedEdges = RectEdges<bool> {true};

    auto outlineEdgeWidths = RectEdges<LayoutUnit> {outlineWidth};
    auto outlineShape =
      BorderShape::ShapeForOutsetRect(styleToUse, paintRect, outerRect, outlineEdgeWidths, closedEdges);

    auto bleedAvoidance = BleedAvoidance::ShrinkBackground;
    auto appliedClipAlready = false;
    auto edges = GetBorderEdgesForOutline(styleToUse, *borderStyle, deviceScaleFactor);
    auto haveAllSolidEdges = BorderPainter::DecorationHasAllSolidEdges(edges);

    BorderPainter {context, deviceScaleFactor}.PaintSides(
      outlineShape,
      {
        hasBorderRadius ? Maybe<css::computed::BorderRadius>(styleToUse.BorderRadii()) : std::nullopt,
        edges,
        haveAllSolidEdges,
        outlineShape.OuterShapeIsRectangular(),
        outlineShape.InnerShapeIsRectangular(),
        bleedAvoidance,
        closedEdges,
        appliedClipAlready,
      });
  }

  void OutlinePainter::PaintOutline(const RenderInline &renderer,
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

  void OutlinePainter::PaintOutlineWithLineRects(const RenderInline &renderer, const LayoutPoint &paintOffset,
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
    PaintOutlineWithLineRects(_paintInfo.Context(), DeviceScaleFactor(renderer), renderer.Style(),
                              movedRects);
  }

  void OutlinePainter::PaintOutlineWithLineRects(GraphicsContext &graphicsContext, float deviceScaleFactor,
                                                 const css::ComputedStyle &styleToUse,
                                                 const List<LayoutRect> &lineRects) noexcept
  {
    if (lineRects.size() == 1)
    {
      PaintOutline(graphicsContext, deviceScaleFactor, styleToUse, lineRects[0]);
      return;
    }

    auto outlineOffset = css::ToUsed<float>(styleToUse.OutlineOffset(), styleToUse.UsedZoomForLength());
    auto outlineWidth = css::ToUsed<float>(styleToUse.OutlineWidth(), styleToUse.UsedZoomForLength());

    List<RectF> pixelSnappedRects;
    for (size_t index = 0; index < lineRects.size(); ++index)
    {
      auto rect = lineRects[index];
      rect.Inflate(LayoutUnit(outlineOffset + outlineWidth / 2));
      pixelSnappedRects.push_back(SnapRectToDevicePixels(rect, deviceScaleFactor));
    }
    auto path = PathWithShrinkWrappedRects(pixelSnappedRects, styleToUse.BorderRadii(), outlineOffset,
                                           styleToUse.GetWritingMode(), deviceScaleFactor,
                                           styleToUse.UsedZoomForLength());
    if (path.IsEmpty())
    {
      // Disjoint line spanning inline boxes.
      for (const auto &rect : lineRects)
      {
        PaintOutline(graphicsContext, deviceScaleFactor, styleToUse, rect);
      }
      return;
    }

    auto outlineColor = styleToUse.ColorResolvingCurrentColor(css::PropertyId::OutlineColor);
    auto useTransparencyLayer = !outlineColor.IsOpaque();
    if (useTransparencyLayer)
    {
      graphicsContext.BeginTransparencyLayer(outlineColor.AlphaAsFloat());
      outlineColor = outlineColor.OpaqueColour();
    }

    graphicsContext.SetStrokeColor(outlineColor);
    graphicsContext.SetStrokeThickness(outlineWidth);
    graphicsContext.SetLineStyle(LineStyle::Solid);
    graphicsContext.StrokePath(path);

    if (useTransparencyLayer)
    {
      graphicsContext.EndTransparencyLayer();
    }
  }

  void OutlinePainter::PaintFocusRing(const RenderElement &renderer,
                                      const List<LayoutRect> &focusRingRects) const noexcept
  {
    PaintFocusRing(_paintInfo.Context(), DeviceScaleFactor(renderer), renderer.Style(), focusRingRects);
  }

  void OutlinePainter::PaintFocusRing(GraphicsContext &context, float deviceScaleFactor,
                                      const css::ComputedStyle &style,
                                      const List<LayoutRect> &focusRingRects) noexcept
  {
    krys_debug_assert(style.OutlineStyle() == css::computed::OutlineStyle::Auto);

    auto outlineOffset = css::ToUsed<float>(style.OutlineOffset(), style.UsedZoomForLength());

    List<RectF> pixelSnappedFocusRingRects;
    for (auto rect : focusRingRects)
    {
      rect.Inflate(LayoutUnit(outlineOffset));
      pixelSnappedFocusRingRects.push_back(SnapRectToDevicePixels(rect, deviceScaleFactor));
    }
    auto focusRingColor = style.ColorResolvingCurrentColor(css::PropertyId::OutlineColor);
    if (css::computed::HasBorderRadius(style))
    {
      auto path =
        PathWithShrinkWrappedRects(pixelSnappedFocusRingRects, style.BorderRadii(), outlineOffset,
                                   style.GetWritingMode(), deviceScaleFactor, style.UsedZoomForLength());
      if (path.IsEmpty())
      {
        for (auto rect : pixelSnappedFocusRingRects)
        {
          path.AddRect(rect);
        }
      }
      DrawFocusRing(context, path, style, focusRingColor);
    }
    else
    {
      DrawFocusRing(context, pixelSnappedFocusRingRects, style, focusRingColor);
    }
  }

  List<LayoutRect>
    OutlinePainter::CollectFocusRingRects(const RenderElement &renderer, const LayoutPoint &additionalOffset,
                                          const RenderLayerModelObject *paintContainer) noexcept
  {
    List<LayoutRect> rects;
    CollectFocusRingRects(renderer, rects, additionalOffset, paintContainer);
    return rects;
  }

  void OutlinePainter::CollectFocusRingRects(const RenderElement &renderer, List<LayoutRect> &rects,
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

  void OutlinePainter::CollectFocusRingRectsForInline(const RenderInline &renderer, List<LayoutRect> &rects,
                                                      const LayoutPoint &additionalOffset,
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

  void OutlinePainter::CollectFocusRingRectsForInlineChildren(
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

  bool OutlinePainter::CollectFocusRingRectsForListBox(const RenderListBox &renderer, List<LayoutRect> &rects,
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

  bool OutlinePainter::CollectFocusRingRectsForBlock(const RenderBlock &renderer, List<LayoutRect> &rects,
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

  void OutlinePainter::CollectFocusRingRectsForChildBox(const RenderBox &box, List<LayoutRect> &rects,
                                                        const LayoutPoint &additionalOffset,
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

  namespace
  {
    KRYS_NODISCARD std::pair<PointF, PointF> StartAndEndPointsForCorner(const PointGraphF::Edge &fromEdge,
                                                                        const PointGraphF::Edge &toEdge,
                                                                        const SizeF &radius) noexcept
    {
      SizeF fromEdgeVector = *fromEdge.second - *fromEdge.first;
      SizeF toEdgeVector = *toEdge.second - *toEdge.first;

      PointF fromEdgeNorm = ToPointF(fromEdgeVector);
      fromEdgeNorm.Normalise();
      SizeF fromOffset = SizeF(radius.Width() * fromEdgeNorm.X(), radius.Height() * fromEdgeNorm.Y());
      PointF startPoint = *fromEdge.second - fromOffset;

      PointF toEdgeNorm = ToPointF(toEdgeVector);
      toEdgeNorm.Normalise();
      SizeF toOffset = SizeF(radius.Width() * toEdgeNorm.X(), radius.Height() * toEdgeNorm.Y());
      PointF endPoint = *toEdge.first + toOffset;
      return std::make_pair(startPoint, endPoint);
    }

    enum class CornerType : uint8
    {
      TopLeft,
      TopRight,
      BottomRight,
      BottomLeft,
      Other,
    };

    KRYS_NODISCARD CornerType GetCornerType(const PointGraphF::Edge &fromEdge,
                                            const PointGraphF::Edge &toEdge) noexcept
    {
      auto fromEdgeVector = *fromEdge.second - *fromEdge.first;
      auto toEdgeVector = *toEdge.second - *toEdge.first;

      if (fromEdgeVector.Height() < 0 && toEdgeVector.Width() > 0)
      {
        return CornerType::TopLeft;
      }
      if (fromEdgeVector.Width() > 0 && toEdgeVector.Height() > 0)
      {
        return CornerType::TopRight;
      }
      if (fromEdgeVector.Height() > 0 && toEdgeVector.Width() < 0)
      {
        return CornerType::BottomRight;
      }
      if (fromEdgeVector.Width() < 0 && toEdgeVector.Height() < 0)
      {
        return CornerType::BottomLeft;
      }
      return CornerType::Other;
    }

    KRYS_NODISCARD CornerType CornerTypeForMultiline(const PointGraphF::Edge &fromEdge,
                                                     const PointGraphF::Edge &toEdge,
                                                     const List<PointF> &corners) noexcept
    {
      auto corner = GetCornerType(fromEdge, toEdge);
      if (corner == CornerType::TopLeft && corners.at(0) == *fromEdge.second)
      {
        return corner;
      }
      if (corner == CornerType::TopRight && corners.at(1) == *fromEdge.second)
      {
        return corner;
      }
      if (corner == CornerType::BottomRight && corners.at(2) == *fromEdge.second)
      {
        return corner;
      }
      if (corner == CornerType::BottomLeft && corners.at(3) == *fromEdge.second)
      {
        return corner;
      }
      return CornerType::Other;
    }

    KRYS_NODISCARD std::pair<PointF, PointF> ControlPointsForBezierCurve(CornerType cornerType,
                                                                         const PointGraphF::Edge &fromEdge,
                                                                         const PointGraphF::Edge &toEdge,
                                                                         const SizeF &radius) noexcept
    {
      PointF cp1;
      PointF cp2;
      switch (cornerType)
      {
        case CornerType::TopLeft:
        {
          cp1 =
            PointF(fromEdge.second->X(), fromEdge.second->Y() + radius.Height() * Path::CircleControlPoint());
          cp2 = PointF(toEdge.first->X() + radius.Width() * Path::CircleControlPoint(), toEdge.first->Y());
          break;
        }
        case CornerType::TopRight:
        {
          cp1 =
            PointF(fromEdge.second->X() - radius.Width() * Path::CircleControlPoint(), fromEdge.second->Y());
          cp2 = PointF(toEdge.first->X(), toEdge.first->Y() + radius.Height() * Path::CircleControlPoint());
          break;
        }
        case CornerType::BottomRight:
        {
          cp1 =
            PointF(fromEdge.second->X(), fromEdge.second->Y() - radius.Height() * Path::CircleControlPoint());
          cp2 = PointF(toEdge.first->X() - radius.Width() * Path::CircleControlPoint(), toEdge.first->Y());
          break;
        }
        case CornerType::BottomLeft:
        {
          cp1 =
            PointF(fromEdge.second->X() + radius.Width() * Path::CircleControlPoint(), fromEdge.second->Y());
          cp2 = PointF(toEdge.first->X(), toEdge.first->Y() - radius.Height() * Path::CircleControlPoint());
          break;
        }
        case CornerType::Other:
        {
          krys_debug_assert(false);
          break;
        }
      }
      return std::make_pair(cp1, cp2);
    }

    KRYS_NODISCARD RoundedRect::Radii AdjustedRadiiForHuggingCurve(const RoundedRect::Radii &inputRadii,
                                                                   float outlineOffset) noexcept
    {
      // This adjusts the radius so that it follows the border curve even when offset is present.
      auto adjustedRadius = [outlineOffset](const SizeF &radius)
      {
        SizeF expandSize;
        if (radius.Width() > outlineOffset)
        {
          expandSize.SetWidth(std::min(outlineOffset, radius.Width() - outlineOffset));
        }
        if (radius.Height() > outlineOffset)
        {
          expandSize.SetHeight(std::min(outlineOffset, radius.Height() - outlineOffset));
        }
        SizeF adjustedRadius = radius;
        adjustedRadius.Expand(expandSize.Width(), expandSize.Height());
        // Do not go to negative radius.
        return adjustedRadius.ExpandedTo(SizeF(0, 0));
      };

      return {
        adjustedRadius(inputRadii.TopLeft()),
        adjustedRadius(inputRadii.TopRight()),
        adjustedRadius(inputRadii.BottomLeft()),
        adjustedRadius(inputRadii.BottomRight()),
      };
    }

    KRYS_NODISCARD Maybe<RectF> RectFromPolygon(const PointGraphF::Polygon &poly) noexcept
    {
      if (poly.size() != 4)
      {
        return Maybe<RectF>();
      }

      Maybe<PointF> topLeft;
      Maybe<PointF> bottomRight;
      for (size_t i = 0; i < poly.size(); ++i)
      {
        const auto &toEdge = poly[i];
        const auto &fromEdge = (i > 0) ? poly[i - 1] : poly[poly.size() - 1];
        auto corner = GetCornerType(fromEdge, toEdge);
        if (corner == CornerType::TopLeft)
        {
          krys_debug_assert(!topLeft);
          topLeft = *fromEdge.second;
        }
        else if (corner == CornerType::BottomRight)
        {
          krys_debug_assert(!bottomRight);
          bottomRight = *fromEdge.second;
        }
      }
      if (!topLeft || !bottomRight)
      {
        return Maybe<RectF>();
      }
      return RectF(topLeft.value(), bottomRight.value());
    }
  }

  Path OutlinePainter::PathWithShrinkWrappedRects(const List<RectF> &rects,
                                                  const css::computed::BorderRadius &radii,
                                                  float outlineOffset, WritingMode writingMode,
                                                  float deviceScaleFactor, css::ZoomFactor zoom) noexcept
  {
    auto roundedRect = [&radii, outlineOffset, deviceScaleFactor, zoom](const RectF &rect)
    {
      auto adjustedRadii = AdjustedRadiiForHuggingCurve(
        css::ToUsed<RoundedRect::Radii>(radii, rect.Size(), zoom), outlineOffset);
      adjustedRadii.Scale(CalcBorderRadiiConstraintScaleFor(rect, adjustedRadii));

      LayoutRoundedRect layoutRoundedRect(
        LayoutRect(rect), LayoutRoundedRect::Radii(
                            LayoutSize(adjustedRadii.TopLeft()), LayoutSize(adjustedRadii.TopRight()),
                            LayoutSize(adjustedRadii.BottomLeft()), LayoutSize(adjustedRadii.BottomRight())));
      Path path;
      path.AddRoundedRect(layoutRoundedRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor));
      return path;
    };

    if (rects.size() == 1)
    {
      return roundedRect(rects.at(0));
    }

    auto [graph, polys] = PointGraphF::PolygonsForRect(rects);

    // Fall back to corner painting with no radius for empty and disjoint rectangles.
    if (polys.empty() || polys.size() > 1)
    {
      return Path();
    }
    const auto &poly = polys.at(0);
    // Fast path when poly has one rect only.
    Maybe<RectF> rect = RectFromPolygon(poly);
    if (rect)
    {
      return roundedRect(rect.value());
    }

    Path path;
    // Multiline outline needs to match multiline border painting. Only first and last lines are getting
    // rounded borders.
    auto isLeftToRight = writingMode.IsBidiLTR();
    auto firstLineRect = isLeftToRight ? rects.at(0) : rects.at(rects.size() - 1);
    auto lastLineRect = isLeftToRight ? rects.at(rects.size() - 1) : rects.at(0);
    // Adjust radius so that it matches the box border.
    auto firstLineRadii = css::ToUsed<RoundedRect::Radii>(radii, firstLineRect.Size(), zoom);
    auto lastLineRadii = css::ToUsed<RoundedRect::Radii>(radii, lastLineRect.Size(), zoom);
    firstLineRadii.Scale(CalcBorderRadiiConstraintScaleFor(firstLineRect, firstLineRadii));
    lastLineRadii.Scale(CalcBorderRadiiConstraintScaleFor(lastLineRect, lastLineRadii));

    // physical topLeft/topRight/bottomRight/bottomLeft
    auto isHorizontal = writingMode.IsHorizontal();
    auto corners = List<PointF> {
      firstLineRect.MinXMinYCorner(),
      isHorizontal ? lastLineRect.MaxXMinYCorner() : firstLineRect.MaxXMinYCorner(),
      lastLineRect.MaxXMaxYCorner(),
      isHorizontal ? firstLineRect.MinXMaxYCorner() : lastLineRect.MinXMaxYCorner(),
    };

    for (size_t i = 0; i < poly.size(); ++i)
    {
      auto moveOrAddLineTo = [i, &path](const PointF &startPoint)
      {
        if (!i)
        {
          path.MoveTo(startPoint);
        }
        else
        {
          path.AddLineTo(startPoint);
        }
      };
      const auto &toEdge = poly[i];
      const auto &fromEdge = (i > 0) ? poly[i - 1] : poly[poly.size() - 1];
      SizeF radius;
      auto corner = CornerTypeForMultiline(fromEdge, toEdge, corners);
      switch (corner)
      {
        case CornerType::TopLeft:     radius = firstLineRadii.TopLeft(); break;
        case CornerType::TopRight:    radius = lastLineRadii.TopRight(); break;
        case CornerType::BottomRight: radius = lastLineRadii.BottomRight(); break;
        case CornerType::BottomLeft:  radius = firstLineRadii.BottomLeft(); break;
        case CornerType::Other:
          // Do not apply border radius on corners that normal border painting skips. (multiline content)
          moveOrAddLineTo(*fromEdge.second);
          continue;
      }
      auto [startPoint, endPoint] = StartAndEndPointsForCorner(fromEdge, toEdge, radius);
      moveOrAddLineTo(startPoint);

      auto [cp1, cp2] = ControlPointsForBezierCurve(corner, fromEdge, toEdge, radius);
      path.AddBezierCurveTo(cp1, cp2, endPoint);
    }
    path.CloseSubpath();
    return path;
  }
}
