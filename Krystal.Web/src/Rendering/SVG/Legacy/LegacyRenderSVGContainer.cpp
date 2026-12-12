/*
 * Copyright (C) 2004, 2005, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2007, 2008 Rob Buis <buis@kde.org>
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009 Google, Inc. All rights reserved.
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGContainer.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Display/Used/Visibility.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/LayoutRepainter.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResources.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/Rendering/SVG/SVGVisitedRendererTracking.hpp"

namespace krys::web
{
  namespace
  {
    KRYS_NODISCARD bool ShouldSuspendRepaintForChildren(const LegacyRenderSVGContainer &container) noexcept
    {
      // Issuing repaint requires absolute rect which means ancestor tree walk.
      // In cases when a container has many direct children, the overhead of resolving each individual repaint
      // rects is so large that issuing repaint for the container itself ends up being cheaper.
      constexpr static size_t maximumRequiredChildren = 200;
      constexpr static size_t minimumRequiredChildren = 50;

      size_t numberOfChildren = 0;
      for (auto &child : ChildrenOfType<RenderElement>(container))
      {
        ++numberOfChildren;
        if (!child.NeedsLayout() || child.FirstChild())
        {
          return false;
        }
        if (numberOfChildren >= maximumRequiredChildren)
        {
          return true;
        }
      }
      return numberOfChildren >= minimumRequiredChildren;
    }
  }

  LegacyRenderSVGContainer::LegacyRenderSVGContainer(Type type, SVGElement &element,
                                                     css::ComputedStyle &&style,
                                                     EnumSet<SVGModelObjectFlag> svgFlags) noexcept
      : LegacyRenderSVGModelObject(type, element, krys::move(style),
                                   svgFlags | SVGModelObjectFlag::IsContainer
                                     | SVGModelObjectFlag::UsesBoundaryCaching)
  {
  }

  LegacyRenderSVGContainer::~LegacyRenderSVGContainer() noexcept = default;

  void LegacyRenderSVGContainer::Layout() noexcept
  {
    krys_debug_assert(NeedsLayout());

    // LegacyRenderSVGRoot disables paint offset cache for the SVG rendering tree.
    krys_debug_assert(!View().FrameView().LayoutContext().IsPaintOffsetCacheEnabled());
    SetForScope repaintIsSuspendedForChildrenDuringLayoutScope {_repaintIsSuspendedForChildrenDuringLayout,
                                                                ShouldSuspendRepaintForChildren(*this)};

    auto checkForRepaintOverride = _repaintIsSuspendedForChildrenDuringLayout || SelfWillPaint()
                                     ? LayoutRepainter::CheckForRepaint::Yes
                                     : SVGRenderSupport::CheckForSVGRepaintDuringLayout(*this);
    auto shouldIssueFullRepaint = _repaintIsSuspendedForChildrenDuringLayout
                                    ? LayoutRepainter::ShouldAlwaysIssueFullRepaint::Yes
                                    : LayoutRepainter::ShouldAlwaysIssueFullRepaint::No;
    LayoutRepainter repainter(*this, checkForRepaintOverride, shouldIssueFullRepaint,
                              RepaintOutlineBounds::No);

    // Allow LegacyRenderSVGViewportContainer to update its viewport.
    CalcViewport();

    // Allow LegacyRenderSVGTransformableContainer to update its transform.
    bool updatedTransform = CalculateLocalTransform();

    // LegacyRenderSVGViewportContainer needs to set the 'layout size changed' flag.
    DetermineIfLayoutSizeChanged();

    SVGRenderSupport::LayoutChildren(*this, SelfNeedsLayout()
                                              || SVGRenderSupport::FiltersForceContainerLayout(*this));

    // Invalidate all resources of this client if our layout changed.
    SVGResourcesCache::ClientLayoutChanged(*this);

    // At this point LayoutRepainter already grabbed the old bounds,
    // recalculate them now so repaintAfterLayout() uses the new bounds.
    if (_needsBoundariesUpdate || updatedTransform)
    {
      UpdateCachedBoundaries();
      _needsBoundariesUpdate = false;

      // New bounds can affect transforms, so recompute them here if needed.
      CalculateLocalTransform();

      if (auto *parent = Parent())
      {
        parent->InvalidateCachedBoundaries();
      }
    }

    repainter.RepaintAfterLayout();
    ClearNeedsLayout();
  }

  bool LegacyRenderSVGContainer::SelfWillPaint() noexcept
  {
    auto *resources = SVGResourcesCache::CachedResourcesForRenderer(*this);
    return resources && resources->Filter();
  }

  void LegacyRenderSVGContainer::Paint(PaintInfo &paintInfo, const LayoutPoint &) noexcept
  {
    if (paintInfo.Phase != PaintPhase::EventRegion && paintInfo.Context().PaintingDisabled())
    {
      return;
    }

    // Spec: groups w/o children still may render filter content.
    if (!FirstChild() && !SelfWillPaint())
    {
      return;
    }

    RectF repaintRect = RepaintRectInLocalCoordinates();
    if (!SVGRenderSupport::PaintInfoIntersectsRepaintRect(repaintRect, LocalToParentTransform(), paintInfo))
    {
      return;
    }

    PaintInfo childPaintInfo(paintInfo);
    {
      GraphicsContextStateSaver stateSaver(childPaintInfo.Context());

      // Let the LegacyRenderSVGViewportContainer subclass clip if necessary
      ApplyViewportClip(childPaintInfo);

      auto transform = LocalToParentTransform();
      childPaintInfo.ApplyTransform(transform);
      // FIXME: Push the transform onto the event region context, once there's one.

      SVGRenderingContext renderingContext;
      bool continueRendering = true;
      if (childPaintInfo.Phase == PaintPhase::Foreground)
      {
        renderingContext.PrepareToRenderSVGContent(*this, childPaintInfo);
        continueRendering = renderingContext.IsRenderingPrepared();
      }

      if (continueRendering)
      {
        childPaintInfo.UpdateSubtreePaintRootForChildren(this);
        for (auto &child : ChildrenOfType<RenderElement>(*this))
        {
          child.Paint(childPaintInfo, PointI());
        }
      }
    }

    // FIXME: This really should be drawn from local coordinates, but currently we hack it
    // to avoid our clip killing our outline rect. Thus we translate our
    // outline rect into parent coords before drawing.
    // FIXME: This means our focus ring won't share our rotation like it should.
    // We should instead disable our clip during PaintPhase::Outline
    // SVG outlines are painted in the foreground phase (LegacyRenderSVGRoot skips the outline phases).
    if (paintInfo.Phase == PaintPhase::Foreground
        && css::Evaluate<float>(Style().OutlineWidth(), Style().UsedZoomForLength())
        && css::used::Visibility(Style()) == css::computed::Visibility::Visible)
    {
      RectI paintRectInParent = EnclosingRectI(LocalToParentTransform().MapRect(repaintRect));
      PaintOutline(paintInfo, paintRectInParent);
    }
  }

  // addFocusRingRects is called from paintOutline and needs to be in the same coordinates as the paintOuline
  // call
  void LegacyRenderSVGContainer::AddFocusRingRects(List<LayoutRect> &rects, const LayoutPoint &,
                                                   const RenderLayerModelObject *) const noexcept
  {
    LayoutRect paintRectInParent =
      LayoutRect(LocalToParentTransform().MapRect(RepaintRectInLocalCoordinates()));
    if (!paintRectInParent.IsEmpty())
    {
      rects.push_back(paintRectInParent);
    }
  }

  void LegacyRenderSVGContainer::UpdateCachedBoundaries() noexcept
  {
    _strokeBoundingBox = null;
    _repaintBoundingBox = {};
    _accurateRepaintBoundingBox = null;

    auto boundingBoxes = SVGRenderSupport::ComputeContainerBoundingBoxes(*this);
    _objectBoundingBox = boundingBoxes.ObjectBoundingBox;

    SVGRenderSupport::IntersectRepaintRectWithResources(*this, boundingBoxes.RepaintBoundingBox);
    _repaintBoundingBox = boundingBoxes.RepaintBoundingBox;
  }

  RectF LegacyRenderSVGContainer::StrokeBoundingBox() const noexcept
  {
    if (!_strokeBoundingBox)
    {
      // Initialize m_strokeBoundingBox before calling computeContainerStrokeBoundingBox, since recursively
      // referenced markers can cause us to re-enter here.
      _strokeBoundingBox = RectF {};
      _strokeBoundingBox = SVGRenderSupport::ComputeContainerStrokeBoundingBox(*this);
    }
    return *_strokeBoundingBox;
  }

  RectF LegacyRenderSVGContainer::RepaintRectInLocalCoordinates(
    RepaintRectCalculation repaintRectCalculation) const noexcept
  {
    if (repaintRectCalculation == RepaintRectCalculation::Fast)
    {
      return _repaintBoundingBox;
    }

    if (!_accurateRepaintBoundingBox)
    {
      // Initialize m_accurateRepaintBoundingBox before calling computeContainerBoundingBoxes, since
      // recursively referenced markers can cause us to re-enter here.
      _accurateRepaintBoundingBox = RectF {};
      auto boundingBoxes =
        SVGRenderSupport::ComputeContainerBoundingBoxes(*this, RepaintRectCalculation::Accurate);
      SVGRenderSupport::IntersectRepaintRectWithResources(*this, boundingBoxes.RepaintBoundingBox,
                                                          RepaintRectCalculation::Accurate);
      _accurateRepaintBoundingBox = boundingBoxes.RepaintBoundingBox;
    }
    return *_accurateRepaintBoundingBox;
  }

  RectF LegacyRenderSVGContainer::DecoratedBoundingBox() const noexcept
  {
    // The area it may paint, as a mask's buffer must cover it: its fill, stroke and markers with its filter's
    // region, within its clip and mask.
    return RepaintRectInLocalCoordinates(RepaintRectCalculation::Accurate);
  }

  bool LegacyRenderSVGContainer::NodeAtPointF(const HitTestRequest &request, HitTestResult &result,
                                              const PointF &pointInParent,
                                              HitTestAction hitTestAction) noexcept
  {
    // Give LegacyRenderSVGViewportContainer a chance to apply its viewport clip
    if (!PointIsInsideViewportClip(pointInParent))
    {
      return false;
    }

    static SVGVisitedRendererTracking::VisitedSet visitedSet;

    SVGVisitedRendererTracking recursionTracking(visitedSet);
    if (recursionTracking.IsVisiting(*this))
    {
      return false;
    }

    SVGVisitedRendererTracking::Scope recursionScope(recursionTracking, *this);

    PointF localPoint =
      LocalToParentTransform().Inverse().value_or(AffineTransform {}).MapPoint(pointInParent);
    if (!SVGRenderSupport::PointInClippingArea(*this, localPoint))
    {
      return false;
    }

    for (RenderObject *child = LastChild(); child; child = child->PreviousSibling())
    {
      if (child->NodeAtPointF(request, result, localPoint, hitTestAction))
      {
        UpdateHitTestResult(result, LayoutPoint(localPoint));
        if (result.AddNodeToListBasedTestResult(child->GetNode(), request,
                                                HitTestLocation(FlooredLayoutPoint(localPoint)))
            == HitTestProgress::Stop)
        {
          return true;
        }
      }
    }

    // Accessibility wants to return SVG containers, if appropriate.
    if (request.GetType().contains(HitTestRequest::Type::AccessibilityHitTest)
        && ObjectBoundingBox().Contains(localPoint))
    {
      UpdateHitTestResult(result, LayoutPoint(localPoint));
      if (result.AddNodeToListBasedTestResult(NodeForHitTest(), request,
                                              HitTestLocation(FlooredLayoutPoint(localPoint)))
          == HitTestProgress::Stop)
      {
        return true;
      }
    }

    // pointer-events=bounding-box makes it possible for containers to be direct targets.
    if (Style().PointerEvents() == css::computed::PointerEvents::BoundingBox)
    {
      if (!IsObjectBoundingBoxValid())
      {
        return false;
      }
      if (ObjectBoundingBox().Contains(localPoint))
      {
        UpdateHitTestResult(result, LayoutPoint(localPoint));
        return true;
      }
    }
    // 16.4: "If there are no graphics elements whose relevant graphics content is under the pointer (i.e.,
    // there is no target element), the event is not dispatched."
    return false;
  }
}
