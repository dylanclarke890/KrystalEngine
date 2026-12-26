/*
 * Copyright (C) 2006 Alexander Kellett <lypanov@kde.org>
 * Copyright (C) 2006 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2007, 2008, 2009 Rob Buis <buis@kde.org>
 * Copyright (C) 2009 Google, Inc.
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
 * Copyright (C) 2010 Patrick Gansterer <paroga@paroga.com>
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGImage.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Display/Used/Visibility.hpp"
#include "Krystal.Web/CSS/UI/Used/PointerEvents.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Page/Clients/WebClient.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Painting/ImageQualityController.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestRequest.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestResult.hpp"
#include "Krystal.Web/Rendering/HitTesting/PointerEventsHitRules.hpp"
#include "Krystal.Web/Rendering/LayoutRepainter.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/Replaced/RenderImageResource.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResource.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResources.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/Rendering/SVG/SVGVisitedRendererTracking.hpp"
#include "Krystal.Web/SVG/Elements/SVGImageElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"

namespace krys::web
{
  LegacyRenderSVGImage::LegacyRenderSVGImage(SVGImageElement &element, css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGModelObject(Type::LegacySVGImage, element, krys::move(style),
                                   {SVGModelObjectFlag::UsesBoundaryCaching}),
        _imageResource(CreateUnique<RenderImageResource>())
  {
    ImageResource().Initialize(*this);
    krys_debug_assert(IsLegacyRenderSVGImage());
  }

  LegacyRenderSVGImage::~LegacyRenderSVGImage() noexcept = default;

  void LegacyRenderSVGImage::NotifyFinished(CachedResource &newImage) noexcept
  {
    if (RenderTreeBeingDestroyed())
    {
      return;
    }

    if (auto *frame = ImageElement().NodeDocument().Frame())
    {
      frame->GetWebClient().DidFinishLoadingImageForSVGImage(ImageElement());
    }

    LegacyRenderSVGModelObject::NotifyFinished(newImage);
  }

  void LegacyRenderSVGImage::WillBeDestroyed() noexcept
  {
    ImageResource().Shutdown();
    LegacyRenderSVGModelObject::WillBeDestroyed();
  }

  SVGImageElement &LegacyRenderSVGImage::ImageElement() const noexcept
  {
    return Downcast<SVGImageElement>(LegacyRenderSVGModelObject::GetElement());
  }

  RectF LegacyRenderSVGImage::CalculateObjectBoundingBox() const noexcept
  {
    LayoutSize intrinsicSize;
    if (auto *cachedImage = ImageResource().GetCachedImage())
    {
      intrinsicSize = cachedImage->ImageSizeForRenderer(nullptr, Style().UsedZoom());
    }

    auto &imageElement = ImageElement();
    svg::LengthContext lengthContext(&imageElement);

    auto &style = Style();
    auto &width = style.Width();
    auto &height = style.Height();
    auto usedZoom = style.UsedZoomForLength();

    float concreteWidth;
    if (!width.IsAuto())
    {
      concreteWidth = lengthContext.ValueForLength(width, usedZoom, svg::LengthDirection::Horizontal);
    }
    else if (!height.IsAuto() && !intrinsicSize.IsEmpty())
    {
      concreteWidth = lengthContext.ValueForLength(height, usedZoom, svg::LengthDirection::Vertical)
                      * intrinsicSize.Width() / intrinsicSize.Height();
    }
    else
    {
      concreteWidth = intrinsicSize.Width();
    }

    float concreteHeight;
    if (!height.IsAuto())
    {
      concreteHeight = lengthContext.ValueForLength(height, usedZoom, svg::LengthDirection::Vertical);
    }
    else if (!width.IsAuto() && !intrinsicSize.IsEmpty())
    {
      concreteHeight = lengthContext.ValueForLength(width, usedZoom, svg::LengthDirection::Horizontal)
                       * intrinsicSize.Height() / intrinsicSize.Width();
    }
    else
    {
      concreteHeight = intrinsicSize.Height();
    }

    return {imageElement.X().Value(lengthContext), imageElement.Y().Value(lengthContext), concreteWidth,
            concreteHeight};
  }

  bool LegacyRenderSVGImage::UpdateImageViewport() noexcept
  {
    RectF oldBoundaries = _objectBoundingBox;
    _objectBoundingBox = CalculateObjectBoundingBox();

    bool updatedViewport = false;
    auto imageSourceUrl = GetDocument().CompleteUrl(ImageElement().ImageSourceUrl().value_or(DOMString {}));

    // Images with preserveAspectRatio=none should force non-uniform scaling. This can be achieved
    // by setting the image's container size to its intrinsic size.
    // See: http://www.w3.org/TR/SVG/single-page.html, 7.8 The ‘preserveAspectRatio’ attribute.
    if (ImageElement().PreserveAspectRatio().Align() == svg::Alignment::None)
    {
      if (auto *cachedImage = ImageResource().GetCachedImage())
      {
        LayoutSize intrinsicSize = cachedImage->ImageSizeForRenderer(nullptr, Style().UsedZoom());
        if (intrinsicSize != ImageResource().ImageSize(Style().UsedZoom()))
        {
          ImageResource().SetContainerContext(RoundedSizeI(intrinsicSize), imageSourceUrl);
          updatedViewport = true;
        }
      }
    }

    if (oldBoundaries != _objectBoundingBox)
    {
      if (!updatedViewport)
      {
        ImageResource().SetContainerContext(EnclosingRectI(_objectBoundingBox).Size(), imageSourceUrl);
      }
      updatedViewport = true;
      _needsBoundariesUpdate = true;
    }

    return updatedViewport;
  }

  void LegacyRenderSVGImage::Layout() noexcept
  {
    krys_debug_assert(NeedsLayout());

    auto checkForRepaintOverride = !SelfNeedsLayout()
                                     ? LayoutRepainter::CheckForRepaint::No
                                     : SVGRenderSupport::CheckForSVGRepaintDuringLayout(*this);
    LayoutRepainter repainter(*this, checkForRepaintOverride, {}, RepaintOutlineBounds::No);
    (void)UpdateImageViewport();

    bool transformOrBoundariesUpdate = _needsTransformUpdate || _needsBoundariesUpdate;
    if (_needsTransformUpdate)
    {
      _localTransform = ImageElement().AnimatedLocalTransform();
      _needsTransformUpdate = false;
    }

    if (_needsBoundariesUpdate)
    {
      _repaintBoundingBox = _objectBoundingBox;
      SVGRenderSupport::IntersectRepaintRectWithResources(*this, _repaintBoundingBox);
      _needsBoundariesUpdate = false;
    }

    // Invalidate all resources of this client if our layout changed.
    SVGResourcesCache::ClientLayoutChanged(*this);

    // If our bounds changed, notify the parents.
    if (transformOrBoundariesUpdate)
    {
      if (auto *parent = Parent())
      {
        parent->InvalidateCachedBoundaries();
      }
    }

    repainter.RepaintAfterLayout();
    ClearNeedsLayout();
  }

  void LegacyRenderSVGImage::Paint(PaintInfo &paintInfo, const LayoutPoint &) noexcept
  {
    if (paintInfo.Context().PaintingDisabled() || paintInfo.Phase != PaintPhase::Foreground
        || css::used::Visibility(Style()) == css::computed::Visibility::Hidden
        || !ImageResource().GetCachedImage())
    {
      return;
    }

    RectF boundingBox = RepaintRectInLocalCoordinates();
    if (!SVGRenderSupport::PaintInfoIntersectsRepaintRect(boundingBox, _localTransform, paintInfo))
    {
      return;
    }

    PaintInfo childPaintInfo(paintInfo);
    GraphicsContextStateSaver stateSaver(childPaintInfo.Context());
    childPaintInfo.ApplyTransform(_localTransform);

    if (childPaintInfo.Phase == PaintPhase::Foreground)
    {
      SVGRenderingContext renderingContext(*this, childPaintInfo);

      if (renderingContext.IsRenderingPrepared())
      {
        PaintForeground(childPaintInfo);
      }
    }

    if (css::ToUsed<float>(Style().OutlineWidth(), Style().UsedZoomForLength()))
    {
      PaintOutline(childPaintInfo, LayoutRect(RectI(boundingBox)));
    }
  }

  void LegacyRenderSVGImage::PaintForeground(PaintInfo &paintInfo) noexcept
  {
    RefPtr<Image> image = ImageResource().GetImage();
    if (!image)
    {
      return;
    }

    RectF destRect = _objectBoundingBox;
    RectF srcRect(0, 0, image->Width(), image->Height());

    ImageElement().PreserveAspectRatio().FitImage(destRect, srcRect);

    // FIXME: The HDR content and dynamic range limit options, once there are any.
    ImagePaintingOptions options = {GetImageOrientation(),
                                    ImageQualityController::InterpolationQualityFor(*image, Style())};

    auto &context = paintInfo.Context();
    (void)context.DrawImage(*image, destRect, srcRect, options);

    // FIXME: Tell the document the element painted an image (didPaintImage), for largest contentful paint,
    // once there's one.
  }

  bool LegacyRenderSVGImage::NodeAtPointF(const HitTestRequest &request, HitTestResult &result,
                                          const PointF &pointInParent, HitTestAction hitTestAction) noexcept
  {
    // We only draw in the forground phase, so we only hit-test then.
    if (hitTestAction != HitTestForeground)
    {
      return false;
    }

    PointerEventsHitRules hitRules(PointerEventsHitRules::HitTestingTargetType::SVGImage, request,
                                   css::used::PointerEvents(Style()));
    if (VisibleToHitTesting(&request) || !hitRules.RequireVisible)
    {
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

      if (hitRules.CanHitFill)
      {
        if (_objectBoundingBox.Contains(localPoint))
        {
          UpdateHitTestResult(result, LayoutPoint(localPoint));
          if (result.AddNodeToListBasedTestResult(NodeForHitTest(), request,
                                                  HitTestLocation(FlooredLayoutPoint(localPoint)))
              == HitTestProgress::Stop)
          {
            return true;
          }
        }
      }
    }

    return false;
  }

  void LegacyRenderSVGImage::ImageChanged(WrappedImagePtr, const RectI *) noexcept
  {
    MarkNodeForLayout(dom::LayoutMark::NeedsBoxes);
    if (!Parent())
    {
      return;
    }

    // The image resource defaults to nullImage until the resource arrives.
    // This empty image may be cached by SVG resources which must be invalidated.
    if (auto *resources = SVGResourcesCache::CachedResourcesForRenderer(*this))
    {
      resources->RemoveClientFromCacheAndMarkForInvalidation(*this);
    }

    // Eventually notify parent resources, that we've changed.
    LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidation(*this, false);

    // Update the SVGImageCache sizeAndScales entry in case image loading finished after layout.
    // (https://bugs.webkit.org/show_bug.cgi?id=99489)
    _objectBoundingBox = RectF();
    if (UpdateImageViewport())
    {
      SetNeedsLayout();
    }

    Repaint();

    // FIXME: Tell the document the element loaded an image (didLoadImage), for largest contentful paint, once
    // there's one.
  }

  void LegacyRenderSVGImage::AddFocusRingRects(List<LayoutRect> &rects, const LayoutPoint &,
                                               const RenderLayerModelObject *) const noexcept
  {
    // this is called from paint() after the localTransform has already been applied
    LayoutRect contentRect = LayoutRect(RepaintRectInLocalCoordinates());
    if (!contentRect.IsEmpty())
    {
      rects.push_back(contentRect);
    }
  }
}
