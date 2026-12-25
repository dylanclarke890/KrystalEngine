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

#include "Krystal.Web/Painting/Boxes/OutlinePainter.hpp"
#include "Krystal.Maths/Geometry/PointGraph.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/UI/Computed/UIQueries.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRoundedRect.hpp"
#include "Krystal.Web/Painting/Boxes/BorderPainter.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"

namespace krys::web
{
  namespace
  {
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
