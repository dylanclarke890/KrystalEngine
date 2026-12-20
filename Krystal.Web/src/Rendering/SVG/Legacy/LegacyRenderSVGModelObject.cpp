/*
 * Copyright (c) 2009 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGModelObject.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Web/CSS/Borders/Computed/Shadow.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/UI/Used/Outline.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  LegacyRenderSVGModelObject::LegacyRenderSVGModelObject(Type type, SVGElement &element,
                                                         css::ComputedStyle &&style,
                                                         EnumSet<SVGModelObjectFlag> typeFlags) noexcept
      : RenderElement(type, element, krys::move(style), {},
                      typeFlags | SVGModelObjectFlag::IsLegacy | SVGModelObjectFlag::UsesBoundaryCaching)
  {
    krys_debug_assert(IsLegacyRenderSVGModelObject());
    krys_debug_assert(!IsRenderSVGModelObject());
  }

  LegacyRenderSVGModelObject::~LegacyRenderSVGModelObject() noexcept = default;

  LayoutRect LegacyRenderSVGModelObject::ClippedOverflowRect(const RenderLayerModelObject *repaintContainer,
                                                             VisibleRectContext context) const noexcept
  {
    return SVGRenderSupport::ClippedOverflowRectForRepaint(*this, repaintContainer, context);
  }

  auto LegacyRenderSVGModelObject::RectsForRepaintingAfterLayout(
    const RenderLayerModelObject *repaintContainer, RepaintOutlineBounds repaintOutlineBounds) const noexcept
    -> RepaintRects
  {
    auto rects = RepaintRects {ClippedOverflowRect(repaintContainer, VisibleRectContextForRepaint())};
    if (repaintOutlineBounds == RepaintOutlineBounds::Yes)
    {
      rects.OutlineBoundsRect = OutlineBoundsForRepaint(repaintContainer);
    }

    return rects;
  }

  Maybe<RectF> LegacyRenderSVGModelObject::ComputeFloatVisibleRectInContainer(
    const RectF &rect, const RenderLayerModelObject *container, VisibleRectContext context) const noexcept
  {
    return SVGRenderSupport::ComputeFloatVisibleRectInContainer(*this, rect, container, context);
  }

  void LegacyRenderSVGModelObject::MapLocalToContainer(const RenderLayerModelObject *ancestorContainer,
                                                       TransformState &transformState,
                                                       EnumSet<MapCoordinatesMode>,
                                                       bool *wasFixed) const noexcept
  {
    SVGRenderSupport::MapLocalToContainer(*this, ancestorContainer, transformState, wasFixed);
  }

  const RenderElement *
    LegacyRenderSVGModelObject::PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                       RenderGeometryMap &geometryMap) const noexcept
  {
    return SVGRenderSupport::PushMappingToContainer(*this, ancestorToStopAt, geometryMap);
  }

  namespace
  {
    void AdjustRectForOutlineAndShadow(const LegacyRenderSVGModelObject &renderer, LayoutRect &rect,
                                       const css::ZoomFactor &zoomFactor) noexcept
    {
      auto shadowRect = rect;
      if (!renderer.Style().BoxShadow().IsNone())
      {
        css::computed::AdjustRectForShadow(shadowRect, renderer.Style().BoxShadow(), zoomFactor);
      }

      auto outlineRect = rect;
      auto outlineSize = LayoutUnit {css::used::OutlineSize(renderer.OutlineStyleForRepaint())};
      if (outlineSize)
      {
        outlineRect.Inflate(outlineSize);
      }

      rect = UnionRect(shadowRect, outlineRect);
    }
  }

  // Copied from RenderBox, this method likely requires further refactoring to work easily for both SVG and
  // CSS Box Model content.
  // FIXME: This may also need to move into SVGRenderSupport as the RenderBox version depends
  // on borderBoundingBox() which SVG RenderBox subclases (like SVGRenderBlock) do not implement.
  LayoutRect LegacyRenderSVGModelObject::OutlineBoundsForRepaint(
    const RenderLayerModelObject *repaintContainer) const noexcept
  {
    LayoutRect box = EnclosingLayoutRect(RepaintRectInLocalCoordinates());
    AdjustRectForOutlineAndShadow(*this, box, Style().UsedZoomForLength());

    QuadF containerRelativeQuad = LocalToContainerQuad(RectF(box), repaintContainer);
    return LayoutRect(SnapRectToDevicePixels(LayoutRect(containerRelativeQuad.BoundingBox()),
                                             GetDocument().DeviceScaleFactor()));
  }

  void LegacyRenderSVGModelObject::BoundingRects(List<LayoutRect> &rects,
                                                 const LayoutPoint &accumulatedOffset) const noexcept
  {
    auto rect = LayoutRect {StrokeBoundingBox()};
    rect.MoveBy(accumulatedOffset);
    rects.push_back(rect);
  }

  void LegacyRenderSVGModelObject::AbsoluteQuads(List<QuadF> &quads, bool *wasFixed) const noexcept
  {
    quads.push_back(LocalToAbsoluteQuad(StrokeBoundingBox(), MapCoordinatesMode::UseTransforms, wasFixed));
  }

  void LegacyRenderSVGModelObject::WillBeDestroyed() noexcept
  {
    SVGResourcesCache::ClientDestroyed(*this);
    RenderElement::WillBeDestroyed();
  }

  void LegacyRenderSVGModelObject::StyleDidChange(css::StyleDifference diff,
                                                  const css::ComputedStyle *oldStyle) noexcept
  {
    if (diff == css::StyleDifferenceResult::Layout)
    {
      InvalidateCachedBoundaries();
      if (css::computed::AffectsTransform(Style())
          || (oldStyle && css::computed::AffectsTransform(*oldStyle)))
      {
        SetNeedsTransformUpdate();
      }
    }
    RenderElement::StyleDidChange(diff, oldStyle);
    SVGResourcesCache::ClientStyleChanged(*this, diff, oldStyle, Style());
  }

  bool LegacyRenderSVGModelObject::NodeAtPoint(const HitTestRequest &, HitTestResult &,
                                               const HitTestLocation &, const LayoutPoint &,
                                               HitTestAction) noexcept
  {
    krys_debug_assert(false);
    return false;
  }

  void LegacyRenderSVGModelObject::AddFocusRingRects(List<LayoutRect> &, const LayoutPoint &,
                                                     const RenderLayerModelObject *) const noexcept
  {
  }

  SVGElement &LegacyRenderSVGModelObject::GetElement() const noexcept
  {
    return Downcast<SVGElement>(NodeForNonAnonymous());
  }
}
