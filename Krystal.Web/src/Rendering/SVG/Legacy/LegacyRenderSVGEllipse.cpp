/*
 * Copyright (C) 2012 Google, Inc.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY UNIVERSITY OF SZEGED ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL UNIVERSITY OF SZEGED OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGEllipse.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/SVG/Elements/SVGCircleElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGEllipseElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  LegacyRenderSVGEllipse::LegacyRenderSVGEllipse(SVGGraphicsElement &element,
                                                 css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGShape(Type::LegacySVGEllipse, element, krys::move(style))
  {
  }

  LegacyRenderSVGEllipse::~LegacyRenderSVGEllipse() noexcept = default;

  void LegacyRenderSVGEllipse::UpdateShapeFromElement() noexcept
  {
    // Before creating a new object we need to clear the cached bounding box
    // to avoid using garbage.
    ClearPath();
    _shapeType = ShapeType::Empty;
    _fillBoundingBox = RectF();
    _strokeBoundingBox = null;
    _approximateStrokeBoundingBox = null;
    _center = PointF();
    _radii = SizeF();

    CalculateRadiiAndCenter();

    // Spec: "A negative value is illegal. A value of zero disables rendering of the element."
    if (_radii.IsEmpty())
    {
      return;
    }

    if (_radii.Width() == _radii.Height())
    {
      _shapeType = ShapeType::Circle;
    }
    else
    {
      _shapeType = ShapeType::Ellipse;
    }

    if (HasNonScalingStroke())
    {
      // Fallback to path-based approach if shape has a non-scaling stroke.
      _fillBoundingBox = EnsurePath().BoundingRect();
      return;
    }

    _fillBoundingBox = RectF(_center.X() - _radii.Width(), _center.Y() - _radii.Height(), 2 * _radii.Width(),
                             2 * _radii.Height());
    auto strokeBoundingBox = _fillBoundingBox;
    if (!Style().Stroke().IsNone())
    {
      strokeBoundingBox.Inflate(StrokeWidth() / 2);
    }
    _strokeBoundingBox = strokeBoundingBox;
  }

  void LegacyRenderSVGEllipse::CalculateRadiiAndCenter() noexcept
  {
    auto &graphicsElement = GraphicsElement();
    svg::LengthContext lengthContext(&graphicsElement);
    _center = PointF(lengthContext.ValueForLength(Style().Cx(), Style().UsedZoomForLength(),
                                                  svg::LengthDirection::Horizontal),
                     lengthContext.ValueForLength(Style().Cy(), Style().UsedZoomForLength(),
                                                  svg::LengthDirection::Vertical));
    if (Is<SVGCircleElement>(graphicsElement))
    {
      float radius = lengthContext.ValueForLength(Style().R(), Style().UsedZoomForLength());
      _radii = SizeF(radius, radius);
      return;
    }

    krys_debug_assert(Is<SVGEllipseElement>(graphicsElement));

    const auto &rx = Style().Rx();
    const auto &ry = Style().Ry();
    _radii = SizeF(lengthContext.ValueForLength(rx.IsAuto() ? ry : rx, Style().UsedZoomForLength(),
                                                svg::LengthDirection::Horizontal),
                   lengthContext.ValueForLength(ry.IsAuto() ? rx : ry, Style().UsedZoomForLength(),
                                                svg::LengthDirection::Vertical));
    if (rx.IsAuto())
    {
      _radii.SetWidth(_radii.Height());
    }
    else if (ry.IsAuto())
    {
      _radii.SetHeight(_radii.Width());
    }
  }

  void LegacyRenderSVGEllipse::FillShape(GraphicsContext &context) const noexcept
  {
    if (HasPath())
    {
      LegacyRenderSVGShape::FillShape(context);
      return;
    }
    context.FillEllipse(_fillBoundingBox);
  }

  void LegacyRenderSVGEllipse::StrokeShape(GraphicsContext &context) const noexcept
  {
    if (Style().Stroke().IsNone() || !Style().StrokeWidth().IsPossiblyPositive())
    {
      return;
    }
    if (HasPath())
    {
      LegacyRenderSVGShape::StrokeShape(context);
      return;
    }
    context.StrokeEllipse(_fillBoundingBox);
  }

  bool LegacyRenderSVGEllipse::CanUseStrokeHitTestFastPath() const noexcept
  {
    // Non-scaling-stroke needs special handling.
    if (HasNonScalingStroke())
    {
      return false;
    }

    // We can compute intersections with continuous strokes on circles
    // without using a Path.
    return _shapeType == ShapeType::Circle && Style().StrokeDashArray().IsNone();
  }

  bool
    LegacyRenderSVGEllipse::ShapeDependentStrokeContains(const PointF &point,
                                                         PointCoordinateSpace pointCoordinateSpace) noexcept
  {
    if (_radii.IsEmpty())
    {
      return false;
    }

    // The optimized code below does not support dash strokes and non-circle shape.
    // Thus we fallback to path-based approach in that case.
    if (!CanUseStrokeHitTestFastPath())
    {
      (void)EnsurePath();
      return LegacyRenderSVGShape::ShapeDependentStrokeContains(point, pointCoordinateSpace);
    }

    float halfStrokeWidth = StrokeWidth() / 2;
    PointF centerOffset = PointF(_center.X() - point.X(), _center.Y() - point.Y());
    return std::abs(centerOffset.Length() - _radii.Width()) <= halfStrokeWidth;
  }

  bool LegacyRenderSVGEllipse::ShapeDependentFillContains(const PointF &point, const WindRule) const noexcept
  {
    if (_radii.IsEmpty())
    {
      return false;
    }

    PointF center = PointF(_center.X() - point.X(), _center.Y() - point.Y());

    // This works by checking if the point satisfies the ellipse equation.
    // (x/rX)^2 + (y/rY)^2 <= 1
    float xrX = center.X() / _radii.Width();
    float yrY = center.Y() / _radii.Height();
    return xrX * xrX + yrY * yrY <= 1.0;
  }

  bool LegacyRenderSVGEllipse::IsRenderingDisabled() const noexcept
  {
    // A radius of zero disables rendering of the element, and results in an empty bounding box.
    return _fillBoundingBox.IsEmpty();
  }
}
