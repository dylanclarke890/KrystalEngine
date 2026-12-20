/*
 * Copyright (C) 2004, 2005, 2007, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007, 2008 Rob Buis <buis@kde.org>
 * Copyright (C) Research In Motion Limited 2009-2010. All rights reserved.
 * Copyright (C) 2023 Apple Inc. All rights reserved.
 * Copyright (C) 2016 Google Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceMarker.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Rendering/Painting/PaintInfo.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/SVG/Elements/SVGMarkerElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"

namespace krys::web
{
  LegacyRenderSVGResourceMarker::LegacyRenderSVGResourceMarker(SVGMarkerElement &element,
                                                               css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGResourceContainer(Type::LegacySVGResourceMarker, element, krys::move(style))
  {
  }

  LegacyRenderSVGResourceMarker::~LegacyRenderSVGResourceMarker() noexcept = default;

  SVGMarkerElement &LegacyRenderSVGResourceMarker::MarkerElement() const noexcept
  {
    return Downcast<SVGMarkerElement>(LegacyRenderSVGResourceContainer::GetElement());
  }

  svg::MarkerUnits LegacyRenderSVGResourceMarker::MarkerUnits() const noexcept
  {
    return MarkerElement().MarkerUnits();
  }

  void LegacyRenderSVGResourceMarker::Layout() noexcept
  {
    // Invalidate all resources if our layout changed.
    if (EverHadLayout() && SelfNeedsLayout())
    {
      LegacyRenderSVGRoot::AddResourceForClientInvalidation(this);
    }

    // RenderSVGHiddenContainer overwrites layout(). We need the
    // layouting of LegacyRenderSVGContainer for calculating  local
    // transformations and repaint.
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): as WebKit.
    LegacyRenderSVGContainer::Layout();
  }

  void LegacyRenderSVGResourceMarker::ApplyViewportClip(PaintInfo &paintInfo) noexcept
  {
    if (SVGRenderSupport::IsOverflowHidden(*this))
    {
      paintInfo.Context().Clip(_viewport);
    }
  }

  RectF LegacyRenderSVGResourceMarker::MarkerBoundaries(
    RepaintRectCalculation repaintRectCalculation, const AffineTransform &markerTransformation) const noexcept
  {
    RectF coordinates = LegacyRenderSVGContainer::RepaintRectInLocalCoordinates(repaintRectCalculation);

    // Map repaint rect into parent coordinate space, in which the marker boundaries have to be evaluated
    coordinates = LocalToParentTransform().MapRect(coordinates);

    return markerTransformation.MapRect(coordinates);
  }

  const AffineTransform &LegacyRenderSVGResourceMarker::LocalToParentTransform() const noexcept
  {
    _localToParentTransform =
      AffineTransform::CreateTranslation(ToSizeF(_viewport.Location())) * ViewportTransform();
    return _localToParentTransform;
    // If this class were ever given a localTransform(), then the above would read:
    // return viewportTranslation * localTransform() * viewportTransform();
  }

  PointF LegacyRenderSVGResourceMarker::ReferencePoint() const noexcept
  {
    // Lengths are in the marker content's coordinates; a percentage is of the view box's size, or without one
    // of the viewport's, which the content's coordinates are then in.
    // https://svgwg.org/svg2-draft/painting.html#MarkerElementRefXAttribute
    auto &markerElement = MarkerElement();
    svg::LengthContext lengthContext(&markerElement);
    auto box = markerElement.HasValidViewBox() ? markerElement.ViewBox().Size() : _viewport.Size();
    auto resolve = [&](const svg::Length &length, float size)
    {
      return length.IsPercentage() ? length.Fraction() * size : length.Value(lengthContext);
    };
    return PointF(resolve(markerElement.RefX(), box.Width()), resolve(markerElement.RefY(), box.Height()));
  }

  Maybe<float> LegacyRenderSVGResourceMarker::Angle() const noexcept
  {
    auto &markerElement = MarkerElement();
    auto orient = markerElement.OrientType();
    if (orient == svg::MarkerOrient::Auto || orient == svg::MarkerOrient::AutoStartReverse)
    {
      return {};
    }
    return markerElement.OrientAngle().Degrees();
  }

  AffineTransform LegacyRenderSVGResourceMarker::MarkerTransformation(const PointF &origin, float autoAngle,
                                                                      float strokeWidth) const noexcept
  {
    bool useStrokeWidth = MarkerElement().MarkerUnits() == svg::MarkerUnits::StrokeWidth;

    AffineTransform transform;
    transform.Translate(origin);
    transform.Rotate(Angle().value_or(autoAngle));
    transform = MarkerContentTransformation(transform, ReferencePoint(), useStrokeWidth ? strokeWidth : -1);
    return transform;
  }

  void LegacyRenderSVGResourceMarker::Draw(PaintInfo &paintInfo, const AffineTransform &transform) noexcept
  {
    auto &markerElement = MarkerElement();
    // An empty viewBox disables rendering.
    if (markerElement.HasAttribute(SVGNames::ViewBoxAttr().LocalName()) && markerElement.HasEmptyViewBox())
    {
      return;
    }

    PaintInfo info(paintInfo);
    GraphicsContextStateSaver stateSaver(info.Context());
    info.ApplyTransform(transform);
    // NOLINTNEXTLINE(bugprone-parent-virtual-call): as WebKit.
    LegacyRenderSVGContainer::Paint(info, PointI());
  }

  AffineTransform LegacyRenderSVGResourceMarker::MarkerContentTransformation(
    const AffineTransform &contentTransformation, const PointF &origin, float strokeWidth) const noexcept
  {
    // The 'origin' coordinate maps to SVGs refX/refY, given in coordinates relative to the viewport
    // established by the marker
    PointF mappedOrigin = ViewportTransform().MapPoint(origin);

    AffineTransform transformation = contentTransformation;
    if (strokeWidth != -1)
    {
      transformation.ScaleNonUniform(strokeWidth, strokeWidth);
    }

    transformation.Translate(-mappedOrigin.X(), -mappedOrigin.Y());
    return transformation;
  }

  AffineTransform LegacyRenderSVGResourceMarker::ViewportTransform() const noexcept
  {
    return MarkerElement().ViewBoxToViewTransform(_viewport.Width(), _viewport.Height());
  }

  void LegacyRenderSVGResourceMarker::CalcViewport() noexcept
  {
    if (!SelfNeedsLayout())
    {
      return;
    }

    auto &markerElement = MarkerElement();
    svg::LengthContext lengthContext(&markerElement);
    float w = markerElement.MarkerWidth().Value(lengthContext);
    float h = markerElement.MarkerHeight().Value(lengthContext);
    _viewport = RectF(0, 0, w, h);
  }
}
