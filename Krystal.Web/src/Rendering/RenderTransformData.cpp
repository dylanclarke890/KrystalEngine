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

#include "Krystal.Web/Rendering/RenderTransformData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Motion/Computed/OffsetPath.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include "Krystal.Web/Painting/Effects/MotionPath.hpp"
#include "Krystal.Web/Rendering/RenderBlock.hpp"
#include "Krystal.Web/Rendering/RenderLayerModelObject.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGModelObject.hpp"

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

    KRYS_NODISCARD Maybe<MotionPathData> MotionPathDataForRenderer(const RenderElement &renderer) noexcept
    {
      const auto &offsetPath = renderer.Style().OffsetPath();
      if (!Is<RenderLayerModelObject>(renderer) || !MotionPath::NeedsContainingBlock(offsetPath))
      {
        return null;
      }
      auto *container = renderer.ContainingBlock();
      if (!container)
      {
        return null;
      }
      auto rect = ContainingBlockRectForRenderer(renderer, *container, offsetPath);
      return MotionPath::MotionPathDataInContainingBlock(
        renderer.Style(), rect, MotionPathOffsetFromContainer(renderer, *container, rect.Rect()));
    }
  }

  TransformOperationData TransformDataForRenderer(RectF boundingBox, const RenderElement *renderer) noexcept
  {
    auto data = TransformOperationData(boundingBox);
    if (renderer)
    {
      data.MotionPathData = MotionPathDataForRenderer(*renderer);
      data.IsSVGRenderer = Is<LegacyRenderSVGModelObject>(*renderer);
      data.Zoom = renderer->Style().UsedZoomForLength();
    }
    return data;
  }
}
