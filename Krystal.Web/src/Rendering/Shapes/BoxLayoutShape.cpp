/*
 * Copyright (C) 2013 Adobe Systems Incorporated. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
 * STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
 * OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/Shapes/BoxLayoutShape.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"
#include <cmath>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD LayoutUnit AdjustRadiusForMarginBoxShape(LayoutUnit radius, LayoutUnit margin) noexcept
    {
      // This algorithm is defined in the CSS Shapes specifcation
      if (!margin)
      {
        return radius;
      }

      LayoutUnit ratio = radius / margin;
      if (ratio < 1)
      {
        return LayoutUnit(radius.ToDouble()
                          + (margin.ToDouble() * (1 + std::pow(ratio.ToDouble() - 1, 3.0))));
      }

      return radius + margin;
    }

    KRYS_NODISCARD LayoutSize ComputeMarginBoxShapeRadius(const LayoutSize &radius,
                                                          const LayoutSize &adjacentMargins) noexcept
    {
      return LayoutSize(AdjustRadiusForMarginBoxShape(radius.Width(), adjacentMargins.Width()),
                        AdjustRadiusForMarginBoxShape(radius.Height(), adjacentMargins.Height()));
    }

    KRYS_NODISCARD LayoutRoundedRect::Radii
      ComputeMarginBoxShapeRadii(const LayoutRoundedRect::Radii &radii,
                                 const RectEdges<LayoutUnit> &margins) noexcept
    {
      return LayoutRoundedRect::Radii(
        ComputeMarginBoxShapeRadius(radii.TopLeft(), LayoutSize(margins.Left(), margins.Top())),
        ComputeMarginBoxShapeRadius(radii.TopRight(), LayoutSize(margins.Right(), margins.Top())),
        ComputeMarginBoxShapeRadius(radii.BottomLeft(), LayoutSize(margins.Left(), margins.Bottom())),
        ComputeMarginBoxShapeRadius(radii.BottomRight(), LayoutSize(margins.Right(), margins.Bottom())));
    }
  }

  LayoutRoundedRect ComputeRoundedRectForBoxShape(css::computed::GeometryBox box,
                                                  const RenderBox &renderer) noexcept
  {
    auto borderWidths = renderer.BorderWidths();
    auto padding = renderer.Padding();
    return ComputeRoundedRectForBoxShape(
      box, renderer.Style(), renderer.BorderBoxRect(),
      {renderer.MarginTop(), renderer.MarginRight(), renderer.MarginBottom(), renderer.MarginLeft()},
      {borderWidths.Top() + padding.Top(), borderWidths.Right() + padding.Right(),
       borderWidths.Bottom() + padding.Bottom(), borderWidths.Left() + padding.Left()});
  }

  LayoutRoundedRect ComputeRoundedRectForBoxShape(css::computed::GeometryBox box,
                                                  const css::ComputedStyle &style,
                                                  const LayoutRect &borderBoxRect,
                                                  const RectEdges<LayoutUnit> &margins,
                                                  const RectEdges<LayoutUnit> &contentInsets) noexcept
  {
    switch (box)
    {
      case css::computed::GeometryBox::MarginBox:
      {
        auto marginBox = borderBoxRect;
        Expand(marginBox, margins);
        if (!css::computed::HasBorderRadius(style))
        {
          return LayoutRoundedRect(marginBox, LayoutRoundedRect::Radii());
        }
        auto borderShape = BorderShape::ShapeForBorderRect(style, borderBoxRect);
        LayoutRoundedRect::Radii radii = ComputeMarginBoxShapeRadii(borderShape.Radii(), margins);
        radii.Scale(CalcBorderRadiiConstraintScaleFor(marginBox, radii));
        return LayoutRoundedRect(marginBox, radii);
      }
      case css::computed::GeometryBox::PaddingBox:
        return BorderShape::ShapeForBorderRect(style, borderBoxRect).DeprecatedInnerRoundedRect();
      // fill-box compute to content-box for HTML elements.
      case css::computed::GeometryBox::FillBox:
      case css::computed::GeometryBox::ContentBox:
        return BorderShape::ShapeForBorderRect(style, borderBoxRect, contentInsets)
          .DeprecatedInnerRoundedRect();
      // stroke-box, view-box compute to border-box for HTML elements.
      case css::computed::GeometryBox::BorderBox:
      case css::computed::GeometryBox::StrokeBox:
      case css::computed::GeometryBox::ViewBox:
      case css::computed::GeometryBox::BoxMissing:
        return BorderShape::ShapeForBorderRect(style, borderBoxRect).DeprecatedRoundedRect();
    }

    krys_debug_assert(false);
    return BorderShape::ShapeForBorderRect(style, borderBoxRect).DeprecatedRoundedRect();
  }

  LayoutRect BoxLayoutShape::ShapeMarginLogicalBoundingBox() const noexcept
  {
    RectF marginBounds(_bounds.Rect());
    if (ShapeMargin() > 0)
    {
      marginBounds.Inflate(ShapeMargin());
    }
    return LayoutRect(marginBounds);
  }

  RoundedRect BoxLayoutShape::ShapeMarginBounds() const noexcept
  {
    auto shapeMargin = this->ShapeMargin();
    if (!shapeMargin)
    {
      return _bounds;
    }

    auto marginBounds = RoundedRect {_bounds};
    marginBounds.Inflate(shapeMargin);
    auto expandedRadii = marginBounds.GetRadii();
    expandedRadii.ExpandEvenIfZero(shapeMargin);
    marginBounds.SetRadii(expandedRadii);
    return marginBounds;
  }

  LineSegment BoxLayoutShape::GetExcludedInterval(LayoutUnit logicalTop,
                                                  LayoutUnit logicalHeight) const noexcept
  {
    const RoundedRect &marginBounds = ShapeMarginBounds();
    if (marginBounds.IsEmpty() || !LineOverlapsShapeMarginBounds(logicalTop, logicalHeight))
    {
      return LineSegment();
    }

    float y1 = logicalTop.ToFloat();
    float y2 = (logicalTop + logicalHeight).ToFloat();
    const RectF &rect = marginBounds.Rect();

    if (!marginBounds.IsRounded())
    {
      return LineSegment(rect.X(), rect.MaxX());
    }

    float topCornerMaxY =
      std::max<float>(marginBounds.TopLeftCorner().MaxY(), marginBounds.TopRightCorner().MaxY());
    float bottomCornerMinY =
      std::min<float>(marginBounds.BottomLeftCorner().Y(), marginBounds.BottomRightCorner().Y());

    if (topCornerMaxY <= bottomCornerMinY && y1 <= topCornerMaxY && y2 >= bottomCornerMinY)
    {
      return LineSegment(rect.X(), rect.MaxX());
    }

    float x1 = rect.MaxX();
    float x2 = rect.X();
    float minXIntercept;
    float maxXIntercept;

    if (y1 <= marginBounds.TopLeftCorner().MaxY() && y2 >= marginBounds.BottomLeftCorner().Y())
    {
      x1 = rect.X();
    }

    if (y1 <= marginBounds.TopRightCorner().MaxY() && y2 >= marginBounds.BottomRightCorner().Y())
    {
      x2 = rect.MaxX();
    }

    if (marginBounds.XInterceptsAtY(y1, minXIntercept, maxXIntercept))
    {
      x1 = std::min<float>(x1, minXIntercept);
      x2 = std::max<float>(x2, maxXIntercept);
    }

    if (marginBounds.XInterceptsAtY(y2, minXIntercept, maxXIntercept))
    {
      x1 = std::min<float>(x1, minXIntercept);
      x2 = std::max<float>(x2, maxXIntercept);
    }

    krys_debug_assert(x2 >= x1);
    return LineSegment(x1, x2);
  }
}
