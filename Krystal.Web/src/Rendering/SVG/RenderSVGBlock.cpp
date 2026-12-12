/*
 * Copyright (C) 2006 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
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

#include "Krystal.Web/Rendering/SVG/RenderSVGBlock.hpp"
#include "Krystal.Maths/Geometry/Quad.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Borders/Computed/Shadow.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/Svg/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  RenderSVGBlock::RenderSVGBlock(Type type, SVGGraphicsElement &element, css::ComputedStyle &&style) noexcept
      : RenderBlockFlow(type, element, krys::move(style), {BlockFlowFlag::IsSVGBlock})
  {
  }

  RenderSVGBlock::~RenderSVGBlock() noexcept = default;

  SVGGraphicsElement &RenderSVGBlock::GraphicsElement() const noexcept
  {
    return Downcast<SVGGraphicsElement>(Downcast<SVGElement>(*RenderBlockFlow::GetElement()));
  }

  void RenderSVGBlock::UpdateFromStyle() noexcept
  {
    RenderBlockFlow::UpdateFromStyle();

    // RenderSVGlock, used by Render(SVGText|ForeignObject), is not allowed to call
    // setHasNonVisibleOverflow(true). RenderBlock assumes a layer to be present when the overflow clip
    // functionality is requested. Both Render(SVGText|ForeignObject) return 'false' on 'requiresLayer'. Fine
    // for RenderSVGText.
    //
    // If we want to support overflow rules for <foreignObject> we can choose between two solutions:
    // a) make LegacyRenderSVGForeignObject require layers and SVG layer aware
    // b) refactor overflow logic out of RenderLayer (as suggested by dhyatt), which is a large task
    //
    // Until this is resolved, disable overflow support. Opera/FF don't support it as well at the moment (Feb
    // 2010).
    //
    // Note: This does NOT affect overflow handling on outer/inner <svg> elements - this is handled
    // manually by LegacyRenderSVGRoot - which owns the documents enclosing root layer and thus works fine.
    SetHasNonVisibleOverflow(false);
  }

  void RenderSVGBlock::BoundingRects(List<LayoutRect> &, const LayoutPoint &) const noexcept
  {
    // This code path should never be taken for SVG, as we're assuming useTransforms=true everywhere,
    // absoluteQuads should be used.
    krys_debug_assert_msg(false, "SVG blocks are mapped with their transforms (AbsoluteQuads)");
  }

  void RenderSVGBlock::AbsoluteQuads(List<QuadF> &quads, bool *wasFixed) const noexcept
  {
    quads.push_back(LocalToAbsoluteQuad(RectF {{}, Size()}, MapCoordinatesMode::UseTransforms, wasFixed));
  }

  void RenderSVGBlock::WillBeDestroyed() noexcept
  {
    SVGResourcesCache::ClientDestroyed(*this);
    RenderBlockFlow::WillBeDestroyed();
  }

  void RenderSVGBlock::StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept
  {
    if (diff == css::StyleDifferenceResult::Layout)
    {
      InvalidateCachedBoundaries();
    }
    RenderBlockFlow::StyleDidChange(diff, oldStyle);
    SVGResourcesCache::ClientStyleChanged(*this, diff, oldStyle, Style());
  }

  void RenderSVGBlock::ComputeOverflow(LayoutUnit oldClientAfterEdge,
                                       EnumSet<ComputeOverflowOptions> options) noexcept
  {
    RenderBlockFlow::ComputeOverflow(oldClientAfterEdge, options);

    const auto &textShadow = Style().TextShadow();
    if (textShadow.IsNone())
    {
      return;
    }

    auto borderRect = BorderBoxRect();
    css::computed::AdjustRectForShadow(borderRect, textShadow, Style().UsedZoomForLength());
    AddVisualOverflow(LayoutRect(SnappedRectI(borderRect)));
  }

  LayoutRect RenderSVGBlock::ClippedOverflowRect(const RenderLayerModelObject *repaintContainer,
                                                 VisibleRectContext context) const noexcept
  {
    return SVGRenderSupport::ClippedOverflowRectForRepaint(*this, repaintContainer, context);
  }

  auto RenderSVGBlock::RectsForRepaintingAfterLayout(const RenderLayerModelObject *repaintContainer,
                                                     RepaintOutlineBounds repaintOutlineBounds) const noexcept
    -> RepaintRects
  {
    auto rects = RepaintRects {SVGRenderSupport::ClippedOverflowRectForRepaint(
      *this, repaintContainer, VisibleRectContextForRepaint())};
    if (repaintOutlineBounds == RepaintOutlineBounds::Yes)
    {
      rects.OutlineBoundsRect = OutlineBoundsForRepaint(repaintContainer);
    }

    return rects;
  }

  auto RenderSVGBlock::ComputeVisibleRectsInContainer(const RepaintRects &rects,
                                                      const RenderLayerModelObject *container,
                                                      VisibleRectContext context) const noexcept
    -> Maybe<RepaintRects>
  {
    // FIXME: computeFloatVisibleRectInContainer() needs to be merged with computeVisibleRectsInContainer().
    auto adjustedRect =
      ComputeFloatVisibleRectInContainer(RectF(rects.ClippedOverflowRect), container, context);
    if (adjustedRect)
    {
      return RepaintRects {EnclosingLayoutRect(*adjustedRect)};
    }

    return null;
  }

  Maybe<RectF> RenderSVGBlock::ComputeFloatVisibleRectInContainer(const RectF &rect,
                                                                  const RenderLayerModelObject *container,
                                                                  VisibleRectContext context) const noexcept
  {
    return SVGRenderSupport::ComputeFloatVisibleRectInContainer(*this, rect, container, context);
  }

  void RenderSVGBlock::MapLocalToContainer(const RenderLayerModelObject *ancestorContainer,
                                           TransformState &transformState, EnumSet<MapCoordinatesMode>,
                                           bool *wasFixed) const noexcept
  {
    SVGRenderSupport::MapLocalToContainer(*this, ancestorContainer, transformState, wasFixed);
  }

  const RenderElement *RenderSVGBlock::PushMappingToContainer(const RenderLayerModelObject *ancestorToStopAt,
                                                              RenderGeometryMap &geometryMap) const noexcept
  {
    return SVGRenderSupport::PushMappingToContainer(*this, ancestorToStopAt, geometryMap);
  }

  LayoutSize RenderSVGBlock::OffsetFromContainer(const RenderElement &container, const LayoutPoint &,
                                                 bool *) const noexcept
  {
    krys_debug_assert(&container == Container());
    krys_debug_assert(!IsInFlowPositioned());
    krys_debug_assert(!IsAbsolutelyPositioned());
    krys_debug_assert(!IsInline());
    (void)container;
    return LocationOffset();
  }
}
