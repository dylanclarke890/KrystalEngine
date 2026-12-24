/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/MotionPath.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Paint/PathMeasure.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPosition.hpp"
#include "Krystal.Web/CSS/Values/Computed/Position.hpp"
#include "Krystal.Web/Graphics/Geometry/RayIntersection.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Web/Rendering/PathOperation.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/TransformOperationData.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD PointF MotionPathOffsetFromContainer(const RenderObject &renderer,
                                                        const RenderBlock &container,
                                                        const RectF &referenceRect) noexcept
    {
      auto offsetFromContainingBlock = renderer.OffsetFromContainer(container, LayoutPoint());
      return PointF(PointF(offsetFromContainingBlock) - referenceRect.Location());
    }

    KRYS_NODISCARD RoundedRect
      ContainingBlockRectForRenderer(const RenderObject &renderer, const RenderBlock &container,
                                     const css::computed::OffsetPath &offsetPath) noexcept
    {
      if (auto box = offsetPath.TryBox())
      {
        auto referenceRect = container.ReferenceBoxRect(box->ReferenceBox());
        auto borderShape = BorderShape::ShapeForBorderRect(container.Style(), LayoutRect(referenceRect));
        return borderShape.DeprecatedPixelSnappedRoundedRect(container.GetDocument().DeviceScaleFactor());
      }

      auto referenceBox = offsetPath.SwitchOn([](const css::keywords::None &)
                                              { return css::computed::GeometryBox::BoxMissing; },
                                              [](const auto &path) { return path.ReferenceBox(); });
      return RoundedRect {SnapRectToDevicePixelsIfNeeded(container.ReferenceBoxRect(referenceBox),
                                                         Downcast<RenderLayerModelObject>(renderer))};
    }

    KRYS_NODISCARD PointF NormalPositionForOffsetPath(const css::computed::OffsetPath &offsetPath,
                                                      const RectF &referenceRect) noexcept
    {
      if (offsetPath.IsRay() || offsetPath.IsBasicShape())
      {
        return referenceRect.Center();
      }
      return {};
    }
  }

  bool MotionPath::NeedsContainingBlock(const css::computed::OffsetPath &offsetPath) noexcept
  {
    if (offsetPath.IsNone())
    {
      return false;
    }
    auto basicShape = offsetPath.TryBasicShape();
    return !basicShape || !std::holds_alternative<css::computed::PathFunction>(basicShape->GetShape());
  }

  MotionPathData MotionPath::MotionPathDataInContainingBlock(const css::ComputedStyle &style,
                                                             const RoundedRect &containingBlockRect,
                                                             PointF offset) noexcept
  {
    const auto &offsetPath = style.OffsetPath();
    auto startingPositionForOffsetPosition = [&](const css::computed::OffsetPosition &offsetPosition,
                                                 const RectF &referenceRect) -> PointF
    {
      // If offset-position is normal, the element doesn't have an offset starting position.
      if (offsetPosition.IsNormal())
      {
        return NormalPositionForOffsetPath(offsetPath, referenceRect);
      }
      // If offset-position is auto, use the top left corner of the box.
      if (offsetPosition.IsAuto())
      {
        return offset;
      }
      return css::ToUsed<PointF>(*offsetPosition.TryPosition(), referenceRect.Size(),
                                 style.UsedZoomForLength());
    };

    MotionPathData data;
    data.ContainingBlockBoundingRect = containingBlockRect;
    data.OffsetFromContainingBlock = offset;
    auto referenceRect = containingBlockRect.Rect();
    const auto &offsetPosition = style.OffsetPosition();
    if (offsetPath.IsBasicShape())
    {
      data.UsedStartingPosition = startingPositionForOffsetPosition(offsetPosition, referenceRect);
    }
    else if (auto ray = offsetPath.TryRay())
    {
      const auto &startingPosition = ray->Ray()->Position;
      data.UsedStartingPosition =
        startingPosition
          ? css::ToUsed<PointF>(*startingPosition, referenceRect.Size(), style.UsedZoomForLength())
          : startingPositionForOffsetPosition(offsetPosition, referenceRect);
    }
    return data;
  }

  Maybe<MotionPathData> MotionPath::MotionPathDataForRenderer(const RenderElement &renderer) noexcept
  {
    const auto &offsetPath = renderer.Style().OffsetPath();
    if (!Is<RenderLayerModelObject>(renderer) || !NeedsContainingBlock(offsetPath))
    {
      return null;
    }
    auto *container = renderer.ContainingBlock();
    if (!container)
    {
      return null;
    }
    auto rect = ContainingBlockRectForRenderer(renderer, *container, offsetPath);
    return MotionPathDataInContainingBlock(renderer.Style(), rect,
                                           MotionPathOffsetFromContainer(renderer, *container, rect.Rect()));
  }

  KRYS_NODISCARD static PathMeasure MeasureAtDistance(const Path &path, float distanceValue) noexcept
  {
    auto pathLength = path.Length();
    float resolvedLength = 0;
    if (path.IsClosed())
    {
      if (pathLength)
      {
        resolvedLength = std::fmod(distanceValue, pathLength);
        if (resolvedLength < 0)
        {
          resolvedLength += pathLength;
        }
      }
    }
    else
    {
      resolvedLength = std::clamp(distanceValue, 0.0f, pathLength);
    }

    krys_debug_assert(resolvedLength >= 0);
    return path.MeasureAtLength(resolvedLength);
  }

  void MotionPath::ApplyMotionPathTransform(TransformationMatrix &matrix,
                                            const TransformOperationData &transformData,
                                            PointF transformOrigin, css::computed::TransformBox transformBox,
                                            const Path &offsetPath, Maybe<PointF> offsetAnchor,
                                            float offsetDistance, float offsetRotate,
                                            bool offsetRotateHasAuto) noexcept
  {
    auto boundingBox = transformData.BoundingBox;
    auto anchor = transformOrigin;

    if (offsetAnchor)
    {
      anchor = *offsetAnchor + boundingBox.Location();
    }

    auto shiftToOrigin = anchor - transformOrigin;

    if (transformData.IsSVGRenderer && transformBox != css::computed::TransformBox::ViewBox)
    {
      anchor += boundingBox.Location();
    }

    auto measure = MeasureAtDistance(offsetPath, offsetDistance);
    matrix.Translate(measure.Point().x, measure.Point().y);

    // Shift element to the anchor specified by offset-anchor.
    matrix.Translate(-anchor.X(), -anchor.Y());

    matrix.Translate(shiftToOrigin.Width(), shiftToOrigin.Height());

    // Apply rotation.
    if (offsetRotateHasAuto)
    {
      matrix.Rotate(measure.Angle() + offsetRotate);
    }
    else
    {
      matrix.Rotate(offsetRotate);
    }

    matrix.Translate(-shiftToOrigin.Width(), -shiftToOrigin.Height());
  }

  bool MotionPath::NeedsUpdateAfterContainingBlockLayout(const css::computed::OffsetPath &offsetPath) noexcept
  {
    return offsetPath.HoldsAlternative<css::computed::RayPath>()
           || offsetPath.HoldsAlternative<css::computed::BoxPath>()
           || offsetPath.HoldsAlternative<css::computed::BasicShapePath>();
  }

  KRYS_NODISCARD static double LengthForRayPath(const css::computed::Ray &ray,
                                                const MotionPathData &data) noexcept
  {
    const auto &boundingBox = data.ContainingBlockBoundingRect.Rect();
    auto distances = DistanceOfPointToSidesOfRect(boundingBox, data.UsedStartingPosition);

    switch (ray.Size)
    {
      case css::RaySize::ClosestSide:
        return std::min({distances.Top(), distances.Bottom(), distances.Left(), distances.Right()});
      case css::RaySize::FarthestSide:
        return std::max({distances.Top(), distances.Bottom(), distances.Left(), distances.Right()});
      case css::RaySize::FarthestCorner:
        return std::hypot(std::max(distances.Left(), distances.Right()),
                          std::max(distances.Top(), distances.Bottom()));
      case css::RaySize::ClosestCorner:
        return std::hypot(std::min(distances.Left(), distances.Right()),
                          std::min(distances.Top(), distances.Bottom()));
      case css::RaySize::Sides:
        return LengthOfRayIntersectionWithBoundingBox(
          boundingBox,
          std::pair<const PointF &, float> {data.UsedStartingPosition, static_cast<float>(ray.Angle.Value)});
    }
    krys_unreachable();
  }

  KRYS_NODISCARD static double LengthForRayContainPath(const RectF &elementRect,
                                                       double computedPathLength) noexcept
  {
    return std::max(0.0, computedPathLength - (std::max(elementRect.Width(), elementRect.Height()) / 2));
  }

  KRYS_NODISCARD static PointF CurrentOffsetForData(const MotionPathData &data) noexcept
  {
    return PointF(data.UsedStartingPosition - data.OffsetFromContainingBlock);
  }

  Maybe<Path> MotionPath::ComputePathForRay(const RayPathOperation &rayPathOperation,
                                            const TransformOperationData &transformData) noexcept
  {
    auto motionPathData = transformData.MotionPathData;
    if (!motionPathData || motionPathData->ContainingBlockBoundingRect.Rect().IsZero())
    {
      return std::nullopt;
    }

    auto elementBoundingBox = transformData.BoundingBox;
    double length = LengthForRayPath(*rayPathOperation.Ray(), *motionPathData);
    if (rayPathOperation.Ray()->Contain)
    {
      length = LengthForRayContainPath(elementBoundingBox, length);
    }

    auto radians = deg2rad(
      static_cast<double>(ToPositiveAngle(static_cast<float>(rayPathOperation.Ray()->Angle.Value))) - 90.0);
    auto point =
      SizeF(static_cast<float>(std::cos(radians) * length), static_cast<float>(std::sin(radians) * length));

    Path path;
    path.MoveTo(CurrentOffsetForData(*motionPathData));
    path.AddLineTo(CurrentOffsetForData(*motionPathData) + point);
    return path;
  }

  KRYS_NODISCARD static RoundedRect OffsetRectForData(const MotionPathData &data) noexcept
  {
    auto rect = data.ContainingBlockBoundingRect;
    auto shiftedPoint = data.OffsetFromContainingBlock;
    shiftedPoint.Scale(-1);
    rect.SetLocation(shiftedPoint);
    return rect;
  }

  Maybe<Path> MotionPath::ComputePathForBox(const BoxPathOperation &,
                                            const TransformOperationData &transformData) noexcept
  {
    if (auto motionPathData = transformData.MotionPathData)
    {
      Path path;
      path.AddRoundedRect(OffsetRectForData(*motionPathData));
      return path;
    }
    return std::nullopt;
  }

  Maybe<Path> MotionPath::ComputePathForShape(const ShapePathOperation &pathOperation,
                                              const TransformOperationData &transformData) noexcept
  {
    if (auto motionPathData = transformData.MotionPathData)
    {
      auto containingBlockRect = OffsetRectForData(*motionPathData).Rect();
      return krys::SwitchOn(
        pathOperation.GetShape(),
        [&]<css::computed::ShapeWithCenterCoordinate T>(const T &shape) -> Maybe<Path>
        {
          if (!shape->Position)
          {
            return css::PathForCenterCoordinate(*shape, containingBlockRect,
                                                motionPathData->UsedStartingPosition, transformData.Zoom);
          }
          return css::ComputePath(shape, containingBlockRect, transformData.Zoom);
        },
        [&](const auto &shape) -> Maybe<Path>
        { return css::ComputePath(shape, containingBlockRect, transformData.Zoom); });
    }
    return pathOperation.PathForReferenceRect(transformData.BoundingBox, transformData.Zoom);
  }
}
