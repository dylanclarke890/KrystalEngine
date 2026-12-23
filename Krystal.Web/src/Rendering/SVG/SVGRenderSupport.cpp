/*
 * Copyright (C) 2007, 2008 Rob Buis <buis@kde.org>
 * Copyright (C) 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009-2016 Google, Inc. All rights reserved.
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
 * Copyright (C) Research In Motion Limited 2009-2010. All rights reserved.
 * Copyright (C) 2018 Adobe Systems Incorporated. All rights reserved.
 * Copyright (C) 2020-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Shapes/PathComputation.hpp"
#include "Krystal.Web/CSS/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformState.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderAncestorIterator.hpp"
#include "Krystal.Web/Rendering/Iterators/RenderChildIterator.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderGeometryMap.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGForeignObject.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGImage.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceClipper.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceFilter.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMasker.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGShape.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGTransformableContainer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGViewportContainer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResources.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGText.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  LayoutRect SVGRenderSupport::ClippedOverflowRectForRepaint(const RenderElement &renderer,
                                                             const RenderLayerModelObject *repaintContainer,
                                                             const VisibleRectContext &context) noexcept
  {
    // Return early for any cases where we don't actually paint
    if (renderer.IsInsideEntirelyHiddenLayer())
    {
      return {};
    }

    // Pass our local paint rect to computeFloatVisibleRectInContainer() which will
    // map to parent coords and recurse up the parent chain.
    return EnclosingLayoutRect(renderer.ComputeRectFForRepaint(
      renderer.RepaintRectInLocalCoordinates(context.GetRepaintRectCalculation()), repaintContainer));
  }

  Maybe<RectF> SVGRenderSupport::ComputeFloatVisibleRectInContainer(const RenderElement &renderer,
                                                                    const RectF &rect,
                                                                    const RenderLayerModelObject *container,
                                                                    VisibleRectContext context) noexcept
  {
    // Its own layer repaints it if that has a filter.
    if (container == &renderer)
    {
      return rect;
    }

    // Ensure our parent is an SVG object.
    krys_debug_assert(renderer.Parent());
    auto &parent = *renderer.Parent();
    if (!Is<SVGElement>(parent.GetElement()))
    {
      return RectF();
    }

    RectF adjustedRect = rect;
    adjustedRect.Inflate(
      css::ToUsed<float>(renderer.Style().OutlineWidth(), renderer.Style().UsedZoomForLength()));

    // Translate to coords in our parent renderer, and then call computeFloatVisibleRectInContainer() on our
    // parent.
    adjustedRect = renderer.LocalToParentTransform().MapRect(adjustedRect);

    return parent.ComputeFloatVisibleRectInContainer(adjustedRect, container, krys::move(context));
  }

  const RenderElement &SVGRenderSupport::LocalToParentTransform(const RenderElement &renderer,
                                                                AffineTransform &transform) noexcept
  {
    krys_debug_assert(renderer.Parent());
    auto &parent = *renderer.Parent();

    // At the SVG/HTML boundary (aka LegacyRenderSVGRoot), we apply the localToBorderBoxTransform
    // to map an element from SVG viewport coordinates to CSS box coordinates.
    if (auto *svgRoot = DynamicDowncast<LegacyRenderSVGRoot>(parent))
    {
      transform = svgRoot->LocalToBorderBoxTransform() * renderer.LocalToParentTransform();
    }
    else
    {
      transform = renderer.LocalToParentTransform();
    }

    return parent;
  }

  void SVGRenderSupport::MapLocalToContainer(const RenderElement &renderer,
                                             const RenderLayerModelObject *ancestorContainer,
                                             TransformState &transformState, bool *wasFixed) noexcept
  {
    if (ancestorContainer == &renderer)
    {
      return;
    }

    AffineTransform transform;
    auto &parent = LocalToParentTransform(renderer, transform);

    transformState.ApplyTransform(transform);

    EnumSet<MapCoordinatesMode> mode = MapCoordinatesMode::UseTransforms;
    parent.MapLocalToContainer(ancestorContainer, transformState, mode, wasFixed);
  }

  const RenderElement *
    SVGRenderSupport::PushMappingToContainer(const RenderElement &renderer,
                                             const RenderLayerModelObject *ancestorToStopAt,
                                             RenderGeometryMap &geometryMap) noexcept
  {
    krys_debug_assert(ancestorToStopAt != &renderer);
    (void)ancestorToStopAt;

    AffineTransform transform;
    auto &parent = LocalToParentTransform(renderer, transform);

    geometryMap.Push(&renderer, TransformationMatrix(transform));
    return &parent;
  }

  LayoutRepainter::CheckForRepaint
    SVGRenderSupport::CheckForSVGRepaintDuringLayout(const RenderElement &renderer) noexcept
  {
    if (!renderer.CheckForRepaintDuringLayout())
    {
      return LayoutRepainter::CheckForRepaint::No;
    }
    // When a parent container is transformed in SVG, all children will be painted automatically
    // so we are able to skip redundant repaint checks.
    if (auto *parent = DynamicDowncast<LegacyRenderSVGContainer>(renderer.Parent()))
    {
      if (parent->IsRepaintSuspendedForChildren() || parent->DidTransformToRootUpdate())
      {
        return LayoutRepainter::CheckForRepaint::No;
      }
    }
    return LayoutRepainter::CheckForRepaint::Yes;
  }

  namespace
  {
    // https://svgwg.org/svg2-draft/coords.html#BoundingBoxes
    KRYS_NODISCARD bool HasValidBoundingBoxForContainer(const RenderObject &object) noexcept
    {
      if (auto *shape = DynamicDowncast<LegacyRenderSVGShape>(object))
      {
        return !shape->IsRenderingDisabled();
      }

      if (auto *text = DynamicDowncast<RenderSVGText>(object))
      {
        return text->IsObjectBoundingBoxValid();
      }

      if (auto *container = DynamicDowncast<LegacyRenderSVGContainer>(object))
      {
        return !container->IsLegacyRenderSVGHiddenContainer();
      }

      if (auto *foreignObject = DynamicDowncast<LegacyRenderSVGForeignObject>(object))
      {
        return foreignObject->IsObjectBoundingBoxValid();
      }

      if (auto *image = DynamicDowncast<LegacyRenderSVGImage>(object))
      {
        return image->IsObjectBoundingBoxValid();
      }

      return false;
    }
  }

  auto SVGRenderSupport::ComputeContainerBoundingBoxes(const RenderElement &container,
                                                       RepaintRectCalculation repaintRectCalculation) noexcept
    -> ContainerBoundingBoxes
  {
    ContainerBoundingBoxes result;

    for (auto &current : ChildrenOfType<RenderObject>(container))
    {
      if (!HasValidBoundingBoxForContainer(current))
      {
        continue;
      }

      auto &transform = current.LocalToParentTransform();

      auto repaintRect = current.RepaintRectInLocalCoordinates(repaintRectCalculation);
      if (!transform.IsIdentity())
      {
        repaintRect = transform.MapRect(repaintRect);
      }
      if (repaintRect.IsNaN())
      {
        continue;
      }

      result.RepaintBoundingBox.Unite(repaintRect);

      if (auto *childContainer = DynamicDowncast<LegacyRenderSVGContainer>(current);
          childContainer && !childContainer->IsObjectBoundingBoxValid())
      {
        continue;
      }

      auto objectBounds = current.ObjectBoundingBox();
      if (!transform.IsIdentity())
      {
        objectBounds = transform.MapRect(objectBounds);
      }

      if (!result.ObjectBoundingBox)
      {
        result.ObjectBoundingBox = objectBounds;
      }
      else
      {
        result.ObjectBoundingBox->UniteEvenIfEmpty(objectBounds);
      }
    }

    krys_debug_assert(!result.RepaintBoundingBox.IsNaN());
    return result;
  }

  RectF SVGRenderSupport::ComputeContainerStrokeBoundingBox(const RenderElement &container) noexcept
  {
    krys_debug_assert(container.IsLegacyRenderSVGRoot() || container.IsLegacyRenderSVGContainer());
    RectF strokeBoundingBox;

    for (auto &current : ChildrenOfType<RenderObject>(container))
    {
      if (current.IsLegacyRenderSVGHiddenContainer())
      {
        continue;
      }

      // Don't include elements in the union that do not render.
      if (auto *shape = DynamicDowncast<LegacyRenderSVGShape>(current); shape && shape->IsRenderingDisabled())
      {
        continue;
      }

      RectF childStrokeBoundingBox = current.StrokeBoundingBox();
      krys_debug_assert(!childStrokeBoundingBox.IsNaN());

      if (auto *currentElement = DynamicDowncast<RenderElement>(current))
      {
        SVGRenderSupport::IntersectRepaintRectWithResources(*currentElement, childStrokeBoundingBox,
                                                            RepaintRectCalculation::Accurate);
      }
      const AffineTransform &transform = current.LocalToParentTransform();
      if (!transform.IsIdentity())
      {
        childStrokeBoundingBox = transform.MapRect(childStrokeBoundingBox);
      }

      if (!childStrokeBoundingBox.IsNaN())
      {
        strokeBoundingBox.Unite(childStrokeBoundingBox);
      }
    }

    krys_debug_assert(!strokeBoundingBox.IsNaN());
    return strokeBoundingBox;
  }

  bool SVGRenderSupport::PaintInfoIntersectsRepaintRect(const RectF &localRepaintRect,
                                                        const AffineTransform &localTransform,
                                                        const PaintInfo &paintInfo) noexcept
  {
    if (localTransform.IsIdentity())
    {
      return localRepaintRect.Intersects(paintInfo.Rect);
    }

    return localTransform.MapRect(localRepaintRect).Intersects(paintInfo.Rect);
  }

  LegacyRenderSVGRoot *SVGRenderSupport::FindTreeRootObject(RenderElement &start) noexcept
  {
    return LineageOfType<LegacyRenderSVGRoot>(start).First();
  }

  const LegacyRenderSVGRoot *SVGRenderSupport::FindTreeRootObject(const RenderElement &start) noexcept
  {
    return LineageOfType<LegacyRenderSVGRoot>(start).First();
  }

  namespace
  {
    void InvalidateResourcesOfChildren(RenderElement &renderer) noexcept
    {
      krys_debug_assert(!renderer.NeedsLayout());
      if (auto *resources = SVGResourcesCache::CachedResourcesForRenderer(renderer))
      {
        resources->RemoveClientFromCacheAndMarkForInvalidation(renderer, false);
      }

      for (auto &child : ChildrenOfType<RenderElement>(renderer))
      {
        InvalidateResourcesOfChildren(child);
      }
    }

    KRYS_NODISCARD bool LayoutSizeOfNearestViewportChanged(const RenderElement &renderer) noexcept
    {
      for (auto *start = &renderer; start; start = start->Parent())
      {
        if (auto *svgRoot = DynamicDowncast<LegacyRenderSVGRoot>(*start))
        {
          return svgRoot->IsLayoutSizeChanged();
        }
        if (auto *container = DynamicDowncast<LegacyRenderSVGViewportContainer>(*start))
        {
          return container->IsLayoutSizeChanged();
        }
      }
      krys_debug_assert(false);
      return false;
    }
  }

  bool SVGRenderSupport::TransformToRootChanged(RenderElement *ancestor) noexcept
  {
    while (ancestor && !ancestor->IsLegacyRenderSVGRoot())
    {
      if (auto *container = DynamicDowncast<LegacyRenderSVGTransformableContainer>(*ancestor))
      {
        return container->DidTransformToRootUpdate();
      }
      if (auto *container = DynamicDowncast<LegacyRenderSVGViewportContainer>(*ancestor))
      {
        return container->DidTransformToRootUpdate();
      }
      ancestor = ancestor->Parent();
    }

    return false;
  }

  void SVGRenderSupport::LayoutDifferentRootIfNeeded(const RenderElement &renderer) noexcept
  {
    if (auto *resources = SVGResourcesCache::CachedResourcesForRenderer(renderer))
    {
      resources->LayoutDifferentRootIfNeeded(renderer);
    }
  }

  void SVGRenderSupport::LayoutChildren(RenderElement &start, bool selfNeedsLayout) noexcept
  {
    bool layoutSizeChanged = LayoutSizeOfNearestViewportChanged(start);
    bool transformChanged = TransformToRootChanged(&start);
    List<WeakPtr<RenderElement>> elementsThatDidNotReceiveLayout;

    for (auto &child : ChildrenOfType<RenderObject>(start))
    {
      bool needsLayout = selfNeedsLayout;
      bool childEverHadLayout = child.EverHadLayout();

      if (transformChanged)
      {
        // If the transform changed we need to update the text metrics (note: this also happens for
        // layoutSizeChanged=true).
        if (auto *text = DynamicDowncast<RenderSVGText>(child))
        {
          text->SetNeedsTextMetricsUpdate();
        }
        needsLayout = true;
      }

      if (layoutSizeChanged)
      {
        // When selfNeedsLayout is false and the layout size changed, we have to check whether this child uses
        // relative lengths
        if (auto *element = DynamicDowncast<SVGElement>(child.GetNode());
            element && element->HasRelativeLengths())
        {
          // When the layout size changed and when using relative values tell the LegacyRenderSVGShape to
          // update its shape object
          if (auto *shape = DynamicDowncast<LegacyRenderSVGShape>(child))
          {
            shape->SetNeedsShapeUpdate();
          }
          else if (auto *svgText = DynamicDowncast<RenderSVGText>(child))
          {
            svgText->SetNeedsTextMetricsUpdate();
            svgText->SetNeedsPositioningValuesUpdate();
          }

          child.SetNeedsTransformUpdate();
          needsLayout = true;
        }
      }

      if (needsLayout)
      {
        child.SetNeedsLayout(RenderObject::MarkingBehavior::MarkOnlyThis);
      }

      if (child.NeedsLayout())
      {
        auto &childElement = Downcast<RenderElement>(child);
        LayoutDifferentRootIfNeeded(childElement);
        childElement.Layout();
        // Renderers are responsible for repainting themselves when changing, except
        // for the initial paint to avoid potential double-painting caused by non-sensical "old" bounds.
        // We could handle this in the individual objects, but for now it's easier to have
        // parent containers call repaint().  (RenderBlock::layout* has similar logic.)
        if (!childEverHadLayout)
        {
          child.Repaint();
        }
      }
      else if (layoutSizeChanged)
      {
        if (auto *childElement = DynamicDowncast<RenderElement>(child))
        {
          elementsThatDidNotReceiveLayout.push_back(CreateWeakPtr(childElement));
        }
      }

      krys_debug_assert(!child.NeedsLayout());
    }

    if (!layoutSizeChanged)
    {
      krys_debug_assert(elementsThatDidNotReceiveLayout.empty());
      return;
    }

    // If the layout size changed, invalidate all resources of all children that didn't go through the
    // layout() code path.
    for (auto &element : elementsThatDidNotReceiveLayout)
    {
      if (element)
      {
        InvalidateResourcesOfChildren(*element);
      }
    }
  }

  bool SVGRenderSupport::IsOverflowHidden(const RenderElement &renderer) noexcept
  {
    // LegacyRenderSVGRoot should never query for overflow state - it should always clip itself to the initial
    // viewport size.
    krys_debug_assert(!renderer.IsDocumentElementRenderer());

    return css::computed::IsNonVisibleOverflow(renderer.Style().OverflowX());
  }

  void SVGRenderSupport::IntersectRepaintRectWithResources(
    const RenderElement &renderer, RectF &repaintRect, RepaintRectCalculation repaintRectCalculation) noexcept
  {
    // Filter functions draw past the renderer by their outsets.
    if (auto outsets = SVGRenderingContext::CSSFilterOutsets(renderer); !outsets.IsZero())
    {
      repaintRect.Move(static_cast<float>(-outsets.Left()), static_cast<float>(-outsets.Top()));
      repaintRect.Expand(static_cast<float>(outsets.Left() + outsets.Right()),
                         static_cast<float>(outsets.Top() + outsets.Bottom()));
    }

    auto *resources = SVGResourcesCache::CachedResourcesForRenderer(renderer);
    if (!resources)
    {
      return;
    }

    if (auto *filter = resources->Filter())
    {
      repaintRect = filter->ResourceBoundingBox(renderer, repaintRectCalculation);
    }

    if (auto *clipper = resources->Clipper())
    {
      repaintRect.Intersect(clipper->ResourceBoundingBox(renderer, repaintRectCalculation));
    }

    if (auto *masker = resources->Masker())
    {
      repaintRect.Intersect(masker->ResourceBoundingBox(renderer, repaintRectCalculation));
    }
  }

  bool SVGRenderSupport::FiltersForceContainerLayout(const RenderElement &renderer) noexcept
  {
    // If any of this container's children need to be laid out, and a filter is applied
    // to the container, we need to repaint the entire container.
    if (!renderer.NormalChildNeedsLayout())
    {
      return false;
    }

    auto *resources = SVGResourcesCache::CachedResourcesForRenderer(renderer);
    if (!resources || !resources->Filter())
    {
      return false;
    }

    return true;
  }

  namespace
  {
    KRYS_NODISCARD RectF ClipPathReferenceBox(const RenderElement &renderer,
                                              css::computed::GeometryBox boxType) noexcept
    {
      RectF referenceBox;
      switch (boxType)
      {
        case css::computed::GeometryBox::BorderBox:
        case css::computed::GeometryBox::MarginBox:
        case css::computed::GeometryBox::StrokeBox:
        case css::computed::GeometryBox::BoxMissing:
        {
          // FIXME: strokeBoundingBox() takes dasharray into account but shouldn't.
          referenceBox = renderer.StrokeBoundingBox();
          break;
        }
        case css::computed::GeometryBox::ViewBox:
        {
          if (renderer.GetElement())
          {
            auto viewportSize =
              svg::LengthContext(Downcast<SVGElement>(renderer.GetElement())).ViewportSize();
            if (viewportSize)
            {
              referenceBox.SetSize(*viewportSize);
            }
            break;
          }
          [[fallthrough]];
        }
        case css::computed::GeometryBox::ContentBox:
        case css::computed::GeometryBox::FillBox:
        case css::computed::GeometryBox::PaddingBox:
        {
          referenceBox = renderer.ObjectBoundingBox();
          break;
        }
      }
      return referenceBox;
    }

    KRYS_NODISCARD bool IsPointInCSSClippingArea(const RenderElement &renderer, const PointF &point) noexcept
    {
      const auto &clipPath = renderer.Style().ClipPath();
      if (auto basicShape = clipPath.TryBasicShape())
      {
        auto referenceBox = ClipPathReferenceBox(renderer, basicShape->ReferenceBox());
        if (!referenceBox.Contains(point))
        {
          return false;
        }
        return css::ComputePath(basicShape->GetShape(), referenceBox, renderer.Style().UsedZoomForLength())
          .Contains(point, css::ComputeWindRule(basicShape->GetShape()));
      }
      if (auto box = clipPath.TryBox())
      {
        auto referenceBox = ClipPathReferenceBox(renderer, box->ReferenceBox());
        if (!referenceBox.Contains(point))
        {
          return false;
        }
        Path path;
        path.AddRoundedRect(RoundedRect {referenceBox});
        return path.Contains(point);
      }
      return true;
    }
  }

  void SVGRenderSupport::ClipContextToCSSClippingArea(GraphicsContext &context,
                                                      const RenderElement &renderer) noexcept
  {
    const auto &clipPath = renderer.Style().ClipPath();
    if (auto basicShape = clipPath.TryBasicShape())
    {
      auto localToParentTransform = renderer.LocalToParentTransform();

      auto referenceBox = ClipPathReferenceBox(renderer, basicShape->ReferenceBox());
      referenceBox = localToParentTransform.MapRect(referenceBox);

      auto path =
        css::ComputePath(basicShape->GetShape(), referenceBox, renderer.Style().UsedZoomForLength());
      path.Transform(localToParentTransform.Inverse().value_or(AffineTransform {}));

      context.ClipPath(path, css::ComputeWindRule(basicShape->GetShape()));
    }
    else if (auto box = clipPath.TryBox())
    {
      auto referenceBox = ClipPathReferenceBox(renderer, box->ReferenceBox());
      Path path;
      path.AddRoundedRect(RoundedRect {referenceBox});
      context.ClipPath(path);
    }
  }

  bool SVGRenderSupport::PointInClippingArea(const RenderElement &renderer, const PointF &point) noexcept
  {
    const auto &clipPath = renderer.Style().ClipPath();
    if (clipPath.TryBasicShape() || clipPath.TryBox())
    {
      return IsPointInCSSClippingArea(renderer, point);
    }

    // We just take clippers into account to determine if a point is on the node. The Specification may
    // change later and we also need to check maskers.
    auto *resources = SVGResourcesCache::CachedResourcesForRenderer(renderer);
    if (!resources)
    {
      return true;
    }

    if (auto *clipper = resources->Clipper())
    {
      return clipper->HitTestClipContent(renderer.ObjectBoundingBox(), point);
    }

    return true;
  }

  void SVGRenderSupport::StyleChanged(RenderElement &renderer, const css::ComputedStyle *oldStyle) noexcept
  {
    if (renderer.GetElement() && Is<SVGElement>(*renderer.GetElement())
        && (!oldStyle
            || (renderer.Style().MixBlendMode() != css::computed::MixBlendMode::Normal)
                 != (oldStyle->MixBlendMode() != css::computed::MixBlendMode::Normal)))
    {
      SVGRenderSupport::UpdateMaskedAncestorShouldIsolateBlending(renderer);
    }
  }

  bool SVGRenderSupport::IsolatesBlending(const css::ComputedStyle &style) noexcept
  {
    return css::computed::HasPositionedMask(style) || !style.Filter().IsNone()
           || style.MixBlendMode() != css::computed::MixBlendMode::Normal || !style.Opacity().IsOpaque();
  }

  void SVGRenderSupport::UpdateMaskedAncestorShouldIsolateBlending(const RenderElement &renderer) noexcept
  {
    auto *element = renderer.GetElement();
    krys_debug_assert(element);
    krys_debug_assert(Is<SVGElement>(*element));
    for (auto *ancestorElement = element->ParentElement(); ancestorElement;
         ancestorElement = ancestorElement->ParentElement())
    {
      auto *ancestorSVGElement = DynamicDowncast<SVGElement>(*ancestorElement);
      auto *ancestor =
        ancestorSVGElement ? DynamicDowncast<SVGGraphicsElement>(*ancestorSVGElement) : nullptr;
      if (!ancestor)
      {
        continue;
      }
      auto *style = ancestor->ComputedStyle();
      if (!style || !IsolatesBlending(*style))
      {
        continue;
      }
      if (css::computed::HasPositionedMask(*style))
      {
        ancestor->SetShouldIsolateBlending(renderer.Style().MixBlendMode()
                                           != css::computed::MixBlendMode::Normal);
      }
      return;
    }
  }

  void SVGRenderSupport::ApplyStrokeStyleToContext(GraphicsContext &context, const css::ComputedStyle &style,
                                                   const RenderElement &renderer) noexcept
  {
    auto *element = DynamicDowncast<SVGElement>(renderer.GetElement());
    if (!element)
    {
      krys_debug_assert(false);
      return;
    }

    svg::LengthContext lengthContext(element);
    context.SetStrokeThickness(lengthContext.ValueForLength(style.StrokeWidth(), style.UsedZoomForLength()));
    context.SetLineCap(css::ConvertToPlatform(style.StrokeLinecap()));
    context.SetLineJoin(css::ConvertToPlatform(style.StrokeLinejoin()));
    if (style.StrokeLinejoin() == css::computed::StrokeLinejoin::Miter)
    {
      context.SetMiterLimit(style.StrokeMiterLimit().Value.Value);
    }

    const auto &dashes = style.StrokeDashArray();
    if (dashes.IsNone())
    {
      context.SetLineStyle(LineStyle::Solid);
    }
    else
    {
      // Dashes are distances along the path, in pathLength's units if the shape has one.
      auto *geometryElement = DynamicDowncast<SVGGeometryElement>(*element);
      auto *shape = DynamicDowncast<LegacyRenderSVGShape>(renderer);
      float totalLength =
        geometryElement && shape && geometryElement->PathLength() ? shape->GetTotalLength() : 0;
      auto alongPath = [&](float distance)
      {
        return geometryElement ? geometryElement->ScaleDistanceAlongPath(distance, totalLength) : distance;
      };

      bool canSetLineDash = false;
      auto dashArray = List<float>(std::from_range, dashes
                                                      | std::views::transform(
                                                        [&](const auto &dash) -> float
                                                        {
                                                          auto value = alongPath(lengthContext.ValueForLength(
                                                            dash, style.UsedZoomForLength()));
                                                          if (value > 0)
                                                          {
                                                            canSetLineDash = true;
                                                          }
                                                          return value;
                                                        }));

      if (canSetLineDash)
      {
        context.SetLineDash(krys::move(dashArray), alongPath(lengthContext.ValueForLength(
                                                     style.StrokeDashOffset(), style.UsedZoomForLength())));
      }
      else
      {
        context.SetLineStyle(LineStyle::Solid);
      }
    }
  }

  RectF SVGRenderSupport::CalculateApproximateStrokeBoundingBox(const RenderElement &renderer) noexcept
  {
    auto calculateApproximateScalingStrokeBoundingBox = [&](const LegacyRenderSVGShape &shape,
                                                            RectF fillBoundingBox) -> RectF
    {
      // Implementation of
      // https://drafts.csswg.org/css-masking-1/#compute-stroke-bounding-box
      // except that we ignore whether the stroke is none.

      krys_debug_assert(!shape.Style().Stroke().IsNone());

      auto strokeBoundingBox = fillBoundingBox;
      const float strokeWidth = shape.StrokeWidth();
      if (strokeWidth <= 0)
      {
        return strokeBoundingBox;
      }

      float delta = strokeWidth / 2;
      switch (shape.GetShapeType())
      {
        case LegacyRenderSVGShape::ShapeType::Empty:
        {
          // Spec: "A negative value is illegal. A value of zero disables rendering of the element."
          return strokeBoundingBox;
        }
        case LegacyRenderSVGShape::ShapeType::Ellipse:
        case LegacyRenderSVGShape::ShapeType::Circle:
        case LegacyRenderSVGShape::ShapeType::Rectangle:
        case LegacyRenderSVGShape::ShapeType::RoundedRectangle: break;
        case LegacyRenderSVGShape::ShapeType::Path:
        case LegacyRenderSVGShape::ShapeType::Line:
        {
          const auto &style = shape.Style();
          if (shape.GetShapeType() == LegacyRenderSVGShape::ShapeType::Path
              && style.StrokeLinejoin() == css::computed::StrokeLinejoin::Miter)
          {
            auto miter = style.StrokeMiterLimit().Value.Value;
            if (miter < std::numbers::sqrt2_v<float>
                && style.StrokeLinecap() == css::computed::StrokeLinecap::Square)
            {
              delta *= std::numbers::sqrt2_v<float>;
            }
            else
            {
              delta *= std::max(miter, 1.0f);
            }
          }
          else if (style.StrokeLinecap() == css::computed::StrokeLinecap::Square)
          {
            delta *= std::numbers::sqrt2_v<float>;
          }
          break;
        }
      }

      strokeBoundingBox.Inflate(delta);
      return strokeBoundingBox;
    };

    auto calculateApproximateNonScalingStrokeBoundingBox = [&](const LegacyRenderSVGShape &shape,
                                                               RectF fillBoundingBox) -> RectF
    {
      krys_debug_assert(shape.HasPath());
      krys_debug_assert(!shape.Style().Stroke().IsNone());
      krys_debug_assert(shape.HasNonScalingStroke());

      auto strokeBoundingBox = fillBoundingBox;
      auto nonScalingTransform = shape.NonScalingStrokeTransform();
      if (auto inverse = nonScalingTransform.Inverse())
      {
        auto *usePath = shape.NonScalingStrokePath(&shape.GetPath(), nonScalingTransform);
        auto strokeBoundingRect =
          calculateApproximateScalingStrokeBoundingBox(shape, usePath->FastBoundingRect());
        strokeBoundingRect = inverse.value().MapRect(strokeBoundingRect);
        if (!strokeBoundingRect.IsNaN())
        {
          strokeBoundingBox.Unite(strokeBoundingRect);
        }
      }
      return strokeBoundingBox;
    };

    auto calculate = [&](const LegacyRenderSVGShape &shape)
    {
      if (shape.Style().Stroke().IsNone())
      {
        return shape.ObjectBoundingBox();
      }
      if (shape.HasNonScalingStroke())
      {
        return calculateApproximateNonScalingStrokeBoundingBox(shape, shape.ObjectBoundingBox());
      }
      return calculateApproximateScalingStrokeBoundingBox(shape, shape.ObjectBoundingBox());
    };

    const auto &shape = Downcast<LegacyRenderSVGShape>(renderer);
    return shape.AdjustStrokeBoundingBoxForMarkersAndZeroLengthLinecaps(RepaintRectCalculation::Fast,
                                                                        calculate(shape));
  }
}
