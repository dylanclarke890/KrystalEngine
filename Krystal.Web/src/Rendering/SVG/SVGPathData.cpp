/*
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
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

#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGLineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolygonElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPolylineElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGPoint.hpp"
#include "Krystal.Web/SVG/SVGPointList.hpp"

namespace krys::web
{
  namespace
  {
    Path CirclePath(const css::ComputedStyle &style, const svg::LengthContext &lengthContext) noexcept
    {
      Path path;
      float r = lengthContext.ValueForLength(style.R(), style.UsedZoomForLength());
      if (r > 0)
      {
        float cx = lengthContext.ValueForLength(style.Cx(), style.UsedZoomForLength(),
                                                svg::LengthDirection::Horizontal);
        float cy =
          lengthContext.ValueForLength(style.Cy(), style.UsedZoomForLength(), svg::LengthDirection::Vertical);
        path.AddEllipseInRect(RectF(cx - r, cy - r, r * 2, r * 2));
      }
      return path;
    }

    Path EllipsePath(const css::ComputedStyle &style, const svg::LengthContext &lengthContext) noexcept
    {
      // A radius that's `auto` is as long as the other.
      const auto &rxValue = style.Rx().IsAuto() ? style.Ry() : style.Rx();
      const auto &ryValue = style.Ry().IsAuto() ? style.Rx() : style.Ry();
      auto rx = lengthContext.ValueForLength(rxValue, style.UsedZoomForLength(),
                                             style.Rx().IsAuto() ? svg::LengthDirection::Vertical
                                                                 : svg::LengthDirection::Horizontal);
      auto ry = lengthContext.ValueForLength(ryValue, style.UsedZoomForLength(),
                                             style.Ry().IsAuto() ? svg::LengthDirection::Horizontal
                                                                 : svg::LengthDirection::Vertical);
      if (rx <= 0 || ry <= 0)
      {
        return {};
      }

      Path path;
      float cx =
        lengthContext.ValueForLength(style.Cx(), style.UsedZoomForLength(), svg::LengthDirection::Horizontal);
      float cy =
        lengthContext.ValueForLength(style.Cy(), style.UsedZoomForLength(), svg::LengthDirection::Vertical);
      path.AddEllipseInRect(RectF(cx - rx, cy - ry, rx * 2, ry * 2));
      return path;
    }

    Path PathFromLineElement(const SVGLineElement &element, const svg::LengthContext &lengthContext) noexcept
    {
      Path path;
      path.MoveTo(PointF(element.X1().Value(lengthContext), element.Y1().Value(lengthContext)));
      path.AddLineTo(PointF(element.X2().Value(lengthContext), element.Y2().Value(lengthContext)));
      return path;
    }

    Path PathFromPolygonElement(const SVGPolygonElement &element) noexcept
    {
      const auto &points = element.CurrentPoints().Items();
      if (points.empty())
      {
        return {};
      }

      Path path;
      path.MoveTo(points.front()->Value());

      size_t size = points.size();
      for (size_t i = 1; i < size; ++i)
      {
        path.AddLineTo(points[i]->Value());
      }

      path.CloseSubpath();
      return path;
    }

    Path PathFromPolylineElement(const SVGPolylineElement &element) noexcept
    {
      const auto &points = element.CurrentPoints().Items();
      if (points.empty())
      {
        return {};
      }

      Path path;
      path.MoveTo(points.front()->Value());

      size_t size = points.size();
      for (size_t i = 1; i < size; ++i)
      {
        path.AddLineTo(points[i]->Value());
      }
      return path;
    }

    Path RectPath(const css::ComputedStyle &style, const svg::LengthContext &lengthContext) noexcept
    {
      auto usedZoom = style.UsedZoomForLength();
      auto size =
        SizeF {lengthContext.WithinLimits(
                 lengthContext.ValueForLength(style.Width(), usedZoom, svg::LengthDirection::Horizontal),
                 style, svg::LengthDirection::Horizontal),
               lengthContext.WithinLimits(
                 lengthContext.ValueForLength(style.Height(), usedZoom, svg::LengthDirection::Vertical),
                 style, svg::LengthDirection::Vertical)};

      if (size.IsEmpty())
      {
        return {};
      }

      auto location = PointF {
        lengthContext.ValueForLength(style.X(), style.UsedZoomForLength(), svg::LengthDirection::Horizontal),
        lengthContext.ValueForLength(style.Y(), style.UsedZoomForLength(), svg::LengthDirection::Vertical)};

      auto radii = SizeF {
        lengthContext.ValueForLength(style.Rx(), style.UsedZoomForLength(), svg::LengthDirection::Horizontal),
        lengthContext.ValueForLength(style.Ry(), style.UsedZoomForLength(), svg::LengthDirection::Vertical)};

      // Per SVG spec: if one of radii.x() and radii.y() is auto or negative, then the other corner
      // radius value is used. If both are auto or negative, then they are both set to 0.
      if (style.Rx().IsAuto() || radii.Width() < 0)
      {
        radii.SetWidth(std::max(0.f, radii.Height()));
      }
      if (style.Ry().IsAuto() || radii.Height() < 0)
      {
        radii.SetHeight(std::max(0.f, radii.Width()));
      }

      Path path;
      if (radii.Width() <= 0 && radii.Height() <= 0)
      {
        path.AddRect({location, size});
        return path;
      }

      // The used values of 'rx' and 'ry' for a 'rect' are never more than 50% of the used
      // value of width for the same shape.
      radii = radii.ConstrainedBetween(radii, size / 2);

      // FIXME: We currently enforce using beziers here, as at least on CoreGraphics/Lion, as
      // the native method uses a different line dash origin, causing svg/custom/dashOrigin.svg to fail.
      // See bug https://bugs.webkit.org/show_bug.cgi?id=79932 which tracks this issue.
      path.AddRoundedRect(RectF {location, size}, radii);
      return path;
    }
  }

  namespace
  {
    KRYS_NODISCARD Path PathFromUseElement(const SVGUseElement &element) noexcept
    {
      RefPtr<SVGElement> clipChildElement = element.ClipChild();
      if (!clipChildElement)
      {
        return {};
      }

      svg::LengthContext lengthContext(&element);
      auto x = element.X().Value(lengthContext);
      auto y = element.Y().Value(lengthContext);

      auto path = PathFromGraphicsElement(*clipChildElement);
      if (x || y)
      {
        path.Translate(SizeF(x, y));
      }

      return path;
    }
  }

  Path PathFromGraphicsElement(const SVGElement &element) noexcept
  {
    if (auto *use = DynamicDowncast<SVGUseElement>(element))
    {
      return PathFromUseElement(*use);
    }
    if (auto *path = DynamicDowncast<SVGPathElement>(element))
    {
      return path->GetPath();
    }
    auto *renderer = element.Renderer();
    return PathFromShape(element, renderer ? &renderer->Style() : nullptr, svg::LengthContext(&element));
  }

  Path PathFromShape(const SVGElement &element, const css::ComputedStyle *style,
                     const svg::LengthContext &lengthContext) noexcept
  {
    if (style && Is<SVGCircleElement>(element))
    {
      return CirclePath(*style, lengthContext);
    }
    if (style && Is<SVGEllipseElement>(element))
    {
      return EllipsePath(*style, lengthContext);
    }
    if (style && Is<SVGRectElement>(element))
    {
      return RectPath(*style, lengthContext);
    }
    if (style && Is<SVGPathElement>(element))
    {
      return SVGPathElement::GetPath(*style);
    }
    if (auto *line = DynamicDowncast<SVGLineElement>(element))
    {
      return PathFromLineElement(*line, lengthContext);
    }
    if (auto *polygon = DynamicDowncast<SVGPolygonElement>(element))
    {
      return PathFromPolygonElement(*polygon);
    }
    if (auto *polyline = DynamicDowncast<SVGPolylineElement>(element))
    {
      return PathFromPolylineElement(*polyline);
    }
    return {};
  }
}
