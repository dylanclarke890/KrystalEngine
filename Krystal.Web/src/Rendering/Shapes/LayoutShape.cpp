/*
 * Copyright (C) 2012 Adobe Systems Incorporated. All rights reserved.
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

#include "Krystal.Web/Rendering/Shapes/LayoutShape.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/BasicShape.hpp"
#include "Krystal.Web/CSS/Values/Used/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Used/XAndY.hpp"
#include "Krystal.Web/Rendering/Shapes/BoxLayoutShape.hpp"
#include "Krystal.Web/Rendering/Shapes/PolygonLayoutShape.hpp"
#include "Krystal.Web/Rendering/Shapes/RectangleLayoutShape.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD Ref<LayoutShape> CreateInsetShape(const RoundedRect &bounds) noexcept
    {
      krys_debug_assert(bounds.Rect().Width() >= 0 && bounds.Rect().Height() >= 0);
      return AdoptRef(*new BoxLayoutShape(bounds));
    }

    KRYS_NODISCARD Ref<LayoutShape> CreateCircleShape(const PointF &center, float radius,
                                                      float boxLogicalWidth) noexcept
    {
      krys_debug_assert(radius >= 0);
      return AdoptRef(
        *new RectangleLayoutShape(RectF(center.X() - radius, center.Y() - radius, radius * 2, radius * 2),
                                  SizeF(radius, radius), boxLogicalWidth));
    }

    KRYS_NODISCARD Ref<LayoutShape> CreateEllipseShape(const PointF &center, const SizeF &radii,
                                                       float boxLogicalWidth) noexcept
    {
      krys_debug_assert(radii.Width() >= 0 && radii.Height() >= 0);
      return AdoptRef(*new RectangleLayoutShape(
        RectF(center.X() - radii.Width(), center.Y() - radii.Height(), radii.Width() * 2, radii.Height() * 2),
        radii, boxLogicalWidth));
    }

    KRYS_NODISCARD Ref<LayoutShape> CreatePolygonShape(List<PointF> &&vertices,
                                                       float boxLogicalWidth) noexcept
    {
      return AdoptRef(*new PolygonLayoutShape(krys::move(vertices), boxLogicalWidth));
    }

    KRYS_NODISCARD RectF PhysicalRectToLogical(const RectF &rect, float logicalBoxHeight,
                                               WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return rect;
      }
      if (writingMode.IsBlockFlipped())
      {
        return RectF(rect.Y(), logicalBoxHeight - rect.MaxX(), rect.Height(), rect.Width());
      }
      return rect.TransposedRect();
    }

    KRYS_NODISCARD PointF PhysicalPointToLogical(const PointF &point, float logicalBoxHeight,
                                                 WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return point;
      }
      if (writingMode.IsBlockFlipped())
      {
        return PointF(point.Y(), logicalBoxHeight - point.X());
      }
      return point.TransposedPoint();
    }

    KRYS_NODISCARD SizeF PhysicalSizeToLogical(const SizeF &size, WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return size;
      }
      return size.TransposedSize();
    }
  }

  Ref<const LayoutShape> LayoutShape::CreateShape(const css::computed::BasicShape &basicShape,
                                                  const LayoutPoint &borderBoxOffset,
                                                  const LayoutSize &logicalBoxSize, WritingMode writingMode,
                                                  float logicalMargin, css::ZoomFactor zoom) noexcept
  {
    bool horizontalWritingMode = writingMode.IsHorizontal();
    float boxWidth =
      horizontalWritingMode ? logicalBoxSize.Width().ToFloat() : logicalBoxSize.Height().ToFloat();
    float boxHeight =
      horizontalWritingMode ? logicalBoxSize.Height().ToFloat() : logicalBoxSize.Width().ToFloat();
    PointF borderBoxOffsetPoint = borderBoxOffset;

    auto shape = krys::SwitchOn(
      basicShape,
      [&](const css::computed::CircleFunction &circle) -> Ref<LayoutShape>
      {
        auto boxSize = SizeF {boxWidth, boxHeight};
        auto center = css::ResolvePosition(*circle, boxSize, zoom);
        auto radius = css::ResolveRadius(*circle, boxSize, center, zoom);

        auto logicalCenter = PhysicalPointToLogical(center, logicalBoxSize.Height().ToFloat(), writingMode);
        logicalCenter.MoveBy(borderBoxOffsetPoint);

        return CreateCircleShape(logicalCenter, radius, logicalBoxSize.Width().ToFloat());
      },
      [&](const css::computed::EllipseFunction &ellipse) -> Ref<LayoutShape>
      {
        auto boxSize = SizeF {boxWidth, boxHeight};
        auto center = css::ResolvePosition(*ellipse, boxSize, zoom);
        auto radii = css::ResolveRadii(*ellipse, boxSize, center, zoom);

        auto logicalCenter = PhysicalPointToLogical(center, logicalBoxSize.Height().ToFloat(), writingMode);
        logicalCenter.MoveBy(borderBoxOffsetPoint);
        if (!horizontalWritingMode)
        {
          radii = radii.TransposedSize();
        }

        return CreateEllipseShape(logicalCenter, radii, logicalBoxSize.Width().ToFloat());
      },
      [&](const css::computed::InsetFunction &inset) -> Ref<LayoutShape>
      {
        auto left = css::ToUsed<float>(inset->Insets->Left(), boxWidth, zoom);
        auto top = css::ToUsed<float>(inset->Insets->Top(), boxHeight, zoom);

        RectF rect {
          left, top,
          std::max<float>(boxWidth - left - css::ToUsed<float>(inset->Insets->Right(), boxWidth, zoom), 0),
          std::max<float>(boxHeight - top - css::ToUsed<float>(inset->Insets->Bottom(), boxHeight, zoom), 0)};

        auto logicalRect = PhysicalRectToLogical(rect, logicalBoxSize.Height().ToFloat(), writingMode);
        logicalRect.MoveBy(borderBoxOffsetPoint);

        auto boxSize = SizeF(boxWidth, boxHeight);
        auto isBlockLeftToRight = writingMode.IsBlockLeftToRight();
        const auto &radii = inset->Radii;
        auto topLeftRadius = PhysicalSizeToLogical(
          css::ToUsed<SizeF>(horizontalWritingMode || isBlockLeftToRight ? radii.TopLeft() : radii.TopRight(),
                             boxSize, zoom),
          writingMode);
        auto topRightRadius =
          PhysicalSizeToLogical(css::ToUsed<SizeF>(horizontalWritingMode ? radii.TopRight()
                                                   : isBlockLeftToRight  ? radii.BottomLeft()
                                                                         : radii.BottomRight(),
                                                   boxSize, zoom),
                                writingMode);
        auto bottomLeftRadius =
          PhysicalSizeToLogical(css::ToUsed<SizeF>(horizontalWritingMode ? radii.BottomLeft()
                                                   : isBlockLeftToRight  ? radii.TopRight()
                                                                         : radii.TopLeft(),
                                                   boxSize, zoom),
                                writingMode);
        auto bottomRightRadius =
          PhysicalSizeToLogical(css::ToUsed<SizeF>(horizontalWritingMode ? radii.BottomRight()
                                                   : isBlockLeftToRight  ? radii.BottomRight()
                                                                         : radii.BottomLeft(),
                                                   boxSize, zoom),
                                writingMode);
        auto cornerRadii =
          RoundedRect::Radii(topLeftRadius, topRightRadius, bottomLeftRadius, bottomRightRadius);
        if (ShouldFlipStartAndEndPoints(writingMode))
        {
          cornerRadii = {cornerRadii.TopRight(), cornerRadii.TopLeft(), cornerRadii.BottomRight(),
                         cornerRadii.BottomLeft()};
        }

        cornerRadii.Scale(CalcBorderRadiiConstraintScaleFor(logicalRect, cornerRadii));
        return CreateInsetShape(RoundedRect {logicalRect, cornerRadii});
      },
      [&](const css::computed::PolygonFunction &polygon) -> Ref<LayoutShape>
      {
        auto boxSize = SizeF {boxWidth, boxHeight};

        List<PointF> vertices;
        vertices.reserve(polygon->Vertices.size());
        for (const auto &vertex : polygon->Vertices)
        {
          vertices.push_back(
            PhysicalPointToLogical(css::ToUsed<PointF>(vertex, boxSize, zoom)
                                     + SizeF(borderBoxOffsetPoint.X(), borderBoxOffsetPoint.Y()),
                                   logicalBoxSize.Height().ToFloat(), writingMode));
        }

        return CreatePolygonShape(krys::move(vertices), logicalBoxSize.Width().ToFloat());
      },
      [&](const css::computed::PathFunction &) -> Ref<LayoutShape> { krys_unreachable(); },
      [&](const css::computed::ShapeFunction &) -> Ref<LayoutShape> { krys_unreachable(); });

    shape->_writingMode = writingMode;
    shape->_margin = logicalMargin;

    return shape;
  }

  Ref<const LayoutShape> LayoutShape::CreateBoxShape(const LayoutRoundedRect &roundedRect,
                                                     WritingMode writingMode, float logicalMargin) noexcept
  {
    krys_debug_assert(roundedRect.Rect().Width() >= 0 && roundedRect.Rect().Height() >= 0);

    RoundedRect bounds {roundedRect};
    auto shape = AdoptRef(*new BoxLayoutShape(bounds));
    shape->_writingMode = writingMode;
    shape->_margin = logicalMargin;

    return shape;
  }

  Ref<const LayoutShape> LayoutShape::CreateRoundedRect(const RoundedRect &roundedRect, float margin) noexcept
  {
    auto shape = CreateInsetShape(roundedRect);
    shape->_margin = margin;
    return shape;
  }

  Ref<const LayoutShape> LayoutShape::CreateEllipse(const PointF &center, const SizeF &radii,
                                                    float margin) noexcept
  {
    auto shape = CreateEllipseShape(center, radii, 0.f);
    shape->_margin = margin;
    return shape;
  }

  Ref<const LayoutShape> LayoutShape::CreatePolygon(List<PointF> vertices, float margin) noexcept
  {
    auto shape = CreatePolygonShape(krys::move(vertices), 0.f);
    shape->_margin = margin;
    return shape;
  }

  bool LayoutShape::ShouldFlipStartAndEndPoints(WritingMode writingMode) noexcept
  {
    // Start and end flip in horizontal/vertical/sideways-rl with RTL and sideways-lr with LTR (line is either
    // right to left or bottom to top). (see https://www.w3.org/TR/css-writing-modes-4/#line-directions)
    return (writingMode.IsHorizontal() && !writingMode.IsInlineLeftToRight())
           || (!writingMode.IsHorizontal() && !writingMode.IsInlineTopToBottom());
  }
}
