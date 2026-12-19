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
#include "Krystal.Web/CSS/UI/Used/PointerEvents.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGUseElement.hpp"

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

  namespace
  {
    void GetElementCTM(SVGElement *element, AffineTransform &transform) noexcept
    {
      krys_debug_assert(element);

      auto *stopAtElement = svg::NearestViewportElement(*element);
      krys_debug_assert(stopAtElement);

      AffineTransform localTransform;
      Node *current = element;

      while (auto *currentElement = DynamicDowncast<SVGElement>(current))
      {
        localTransform = currentElement->Renderer()->LocalToParentTransform();
        transform = localTransform.Multiply(transform);
        // For getCTM() computation, stop at the nearest viewport element
        if (currentElement == stopAtElement)
        {
          break;
        }

        current = dom::TreeTraversal::ParentOrShadowHostNode(*current);
      }
    }

    // RectF::intersects does not consider horizontal or vertical lines (because of isEmpty()).
    // So special-case handling of such lines.
    KRYS_NODISCARD bool IntersectsAllowingEmpty(const RectF &r, const RectF &other) noexcept
    {
      if (r.IsEmpty() && other.IsEmpty())
      {
        return false;
      }
      if (r.IsEmpty() && !other.IsEmpty())
      {
        return (other.Contains(r.X(), r.Y()) && !other.Contains(r.MaxX(), r.MaxY()))
               || (!other.Contains(r.X(), r.Y()) && other.Contains(r.MaxX(), r.MaxY()));
      }
      if (other.IsEmpty() && !r.IsEmpty())
      {
        return IntersectsAllowingEmpty(other, r);
      }
      return r.Intersects(other);
    }

    // One of the element types that can cause graphics to be drawn onto the target canvas. Specifically:
    // circle, ellipse, image, line, path, polygon, polyline, rect, text and use.
    KRYS_NODISCARD bool IsGraphicsElement(const RenderElement &renderer) noexcept
    {
      return renderer.IsLegacyRenderSVGShape() || renderer.IsRenderSVGText()
             || renderer.IsLegacyRenderSVGImage()
             || Is<SVGUseElement>(Downcast<SVGElement>(*renderer.GetElement()));
    }
  }

  bool LegacyRenderSVGModelObject::CheckIntersection(RenderElement *renderer, const RectF &rect) noexcept
  {
    if (!renderer || css::used::PointerEvents(renderer->Style()) == css::computed::PointerEvents::None)
    {
      return false;
    }
    if (!IsGraphicsElement(*renderer))
    {
      return false;
    }
    AffineTransform ctm;
    auto *svgElement = Downcast<SVGElement>(renderer->GetElement());
    GetElementCTM(svgElement, ctm);
    krys_debug_assert(svgElement->Renderer());
    // FIXME: [SVG] checkEnclosure implementation is inconsistent
    // https://bugs.webkit.org/show_bug.cgi?id=262709
    return IntersectsAllowingEmpty(rect, ctm.MapRect(svgElement->Renderer()->RepaintRectInLocalCoordinates(
                                           RepaintRectCalculation::Accurate)));
  }

  bool LegacyRenderSVGModelObject::CheckEnclosure(RenderElement *renderer, const RectF &rect) noexcept
  {
    if (!renderer || css::used::PointerEvents(renderer->Style()) == css::computed::PointerEvents::None)
    {
      return false;
    }
    if (!IsGraphicsElement(*renderer))
    {
      return false;
    }
    AffineTransform ctm;
    auto *svgElement = Downcast<SVGElement>(renderer->GetElement());
    GetElementCTM(svgElement, ctm);
    krys_debug_assert(svgElement->Renderer());
    // FIXME: [SVG] checkEnclosure implementation is inconsistent
    // https://bugs.webkit.org/show_bug.cgi?id=262709
    return rect.Contains(
      ctm.MapRect(svgElement->Renderer()->RepaintRectInLocalCoordinates(RepaintRectCalculation::Accurate)));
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
