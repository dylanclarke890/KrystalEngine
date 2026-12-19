/*
 * Copyright (C) 2011 University of Szeged
 * Copyright (C) 2011 Renata Hodovan <reni@webkit.org>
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/SVG/Elements/SVGRectElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  LegacyRenderSVGRect::LegacyRenderSVGRect(SVGRectElement &element, css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGShape(Type::LegacySVGRect, element, krys::move(style))
  {
  }

  LegacyRenderSVGRect::~LegacyRenderSVGRect() noexcept = default;

  SVGRectElement &LegacyRenderSVGRect::RectElement() const noexcept
  {
    return Downcast<SVGRectElement>(LegacyRenderSVGShape::GraphicsElement());
  }

  void LegacyRenderSVGRect::UpdateShapeFromElement() noexcept
  {
    // Before creating a new object we need to clear the cached bounding box
    // to avoid using garbage.
    ClearPath();
    _shapeType = ShapeType::Empty;
    _fillBoundingBox = RectF();
    _strokeBoundingBox = null;
    _approximateStrokeBoundingBox = null;

    svg::LengthContext lengthContext(&RectElement());
    const auto &style = Style();
    auto usedZoom = style.UsedZoomForLength();
    SizeF boundingBoxSize(
      lengthContext.ValueForLength(style.Width(), usedZoom, svg::LengthDirection::Horizontal),
      lengthContext.ValueForLength(style.Height(), usedZoom, svg::LengthDirection::Vertical));

    // Spec: "A negative value is illegal. A value of zero disables rendering of the element."
    if (boundingBoxSize.IsEmpty())
    {
      return;
    }

    if (lengthContext.ValueForLength(style.Rx(), style.UsedZoomForLength(), svg::LengthDirection::Horizontal)
          > 0
        || lengthContext.ValueForLength(style.Ry(), style.UsedZoomForLength(), svg::LengthDirection::Vertical)
             > 0)
    {
      _shapeType = ShapeType::RoundedRectangle;
    }
    else
    {
      _shapeType = ShapeType::Rectangle;
    }

    if (_shapeType != ShapeType::Rectangle || HasNonScalingStroke())
    {
      // Fallback to path-based approach.
      _fillBoundingBox = EnsurePath().BoundingRect();
      return;
    }

    _fillBoundingBox = RectF(
      PointF(
        lengthContext.ValueForLength(style.X(), style.UsedZoomForLength(), svg::LengthDirection::Horizontal),
        lengthContext.ValueForLength(style.Y(), style.UsedZoomForLength(), svg::LengthDirection::Vertical)),
      boundingBoxSize);

    auto strokeBoundingBox = _fillBoundingBox;
    if (!style.Stroke().IsNone())
    {
      strokeBoundingBox.Inflate(StrokeWidth() / 2);
    }

    _strokeBoundingBox = strokeBoundingBox;
  }

  void LegacyRenderSVGRect::FillShape(GraphicsContext &context) const noexcept
  {
    if (HasPath())
    {
      LegacyRenderSVGShape::FillShape(context);
      return;
    }

    context.FillRect(_fillBoundingBox, FillRequiresClip() ? RequiresClipToRect::Yes : RequiresClipToRect::No);
  }

  void LegacyRenderSVGRect::StrokeShape(GraphicsContext &context) const noexcept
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

    context.StrokeRect(_fillBoundingBox, StrokeWidth());
  }

  bool LegacyRenderSVGRect::CanUseStrokeHitTestFastPath() const noexcept
  {
    // Non-scaling-stroke needs special handling.
    if (HasNonScalingStroke())
    {
      return false;
    }

    // We can compute intersections with simple, continuous strokes on
    // regular rectangles without using a Path.
    return _shapeType == ShapeType::Rectangle && DefinitelyHasSimpleStroke();
  }

  // Returns true if the stroke is continuous and definitely uses miter joins.
  bool LegacyRenderSVGRect::DefinitelyHasSimpleStroke() const noexcept
  {
    // The four angles of a rect are 90 degrees. Using the formula at:
    // http://www.w3.org/TR/SVG/painting.html#StrokeMiterlimitProperty
    // when the join style of the rect is "miter", the ratio of the miterLength
    // to the stroke-width is found to be
    // miterLength / stroke-width = 1 / sin(45 degrees)
    //                            = 1 / (1 / sqrt(2))
    //                            = sqrt(2)
    //                            = 1.414213562373095...
    // When sqrt(2) exceeds the miterlimit, then the join style switches to
    // "bevel". When the miterlimit is greater than or equal to sqrt(2) then
    // the join style remains "miter".
    //
    // An approximation of sqrt(2) is used here because at certain precise
    // miterlimits, the join style used might not be correct (e.g. a miterlimit
    // of 1.4142135 should result in bevel joins, but may be drawn using miter
    // joins).
    return Style().StrokeDashArray().IsNone()
           && Style().StrokeLinejoin() == css::computed::StrokeLinejoin::Miter
           && Style().StrokeMiterLimit().Value.Value >= 1.5;
  }

  bool LegacyRenderSVGRect::ShapeDependentStrokeContains(const PointF &point,
                                                         PointCoordinateSpace pointCoordinateSpace) noexcept
  {
    if (!CanUseStrokeHitTestFastPath())
    {
      (void)EnsurePath();
      return LegacyRenderSVGShape::ShapeDependentStrokeContains(point, pointCoordinateSpace);
    }

    auto halfStrokeWidth = StrokeWidth() / 2;
    auto halfWidth = _fillBoundingBox.Width() / 2;
    auto halfHeight = _fillBoundingBox.Height() / 2;

    auto fillBoundingBoxCenter = PointF(_fillBoundingBox.X() + halfWidth, _fillBoundingBox.Y() + halfHeight);
    auto absDeltaX = std::abs(point.X() - fillBoundingBoxCenter.X());
    auto absDeltaY = std::abs(point.Y() - fillBoundingBoxCenter.Y());

    if (!(absDeltaX <= halfWidth + halfStrokeWidth && absDeltaY <= halfHeight + halfStrokeWidth))
    {
      return false;
    }

    return (halfWidth - halfStrokeWidth <= absDeltaX) || (halfHeight - halfStrokeWidth <= absDeltaY);
  }

  bool LegacyRenderSVGRect::ShapeDependentFillContains(const PointF &point,
                                                       const WindRule fillRule) const noexcept
  {
    if (_shapeType == ShapeType::Empty)
    {
      return false;
    }
    if (_shapeType != ShapeType::Rectangle)
    {
      return LegacyRenderSVGShape::ShapeDependentFillContains(point, fillRule);
    }
    return _fillBoundingBox.Contains(point.X(), point.Y());
  }

  bool LegacyRenderSVGRect::IsRenderingDisabled() const noexcept
  {
    // A width or height of zero disables rendering for the element, and results in an empty bounding box.
    return _fillBoundingBox.IsEmpty();
  }
}
