/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 1999 Antti Koivisto (koivisto@kde.org)
 *           (C) 2005 Allan Sandfeld Jensen (kde@carewolf.com)
 *           (C) 2005, 2006 Samuel Weinig (sam.weinig@gmail.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2010-2013 Google Inc. All rights reserved.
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
 *
 */

#include "Krystal.Web/Painting/Boxes/BoxShadowPainting.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Painting/Boxes/BorderShape.hpp"
#include <algorithm>

namespace krys::web
{
  void PaintBoxShadow(GraphicsContext &context, float deviceScaleFactor, const LayoutRect &paintRect,
                      const css::ComputedStyle &style, css::computed::ShadowStyle shadowStyle,
                      RectEdges<bool> closedEdges, const LayoutRect &dirtyRect) noexcept
  {
    // FIXME: Deal with border-image. Would be great to use border-image as a mask.
    if (context.PaintingDisabled() || style.BoxShadow().IsNone())
    {
      return;
    }

    const auto borderShape = BorderShape::ShapeForBorderRect(style, paintRect, closedEdges);

    bool hasBorderRadius = css::computed::HasBorderRadius(style);

    bool hasOpaqueBackground = style.ColorResolvingCurrentColor(css::PropertyId::BackgroundColor).IsOpaque();
    const auto &zoomFactor = style.UsedZoomForLength();
    for (const auto &shadow : style.BoxShadow())
    {
      if (css::computed::GetShadowStyle(shadow) != shadowStyle)
      {
        continue;
      }

      LayoutSize shadowOffset(LayoutUnit(shadow.Location->x().ResolveZoom(zoomFactor)),
                              LayoutUnit(shadow.Location->y().ResolveZoom(zoomFactor)));
      LayoutUnit shadowPaintingExtent = css::computed::PaintingExtent(shadow, zoomFactor);
      LayoutUnit shadowSpread = LayoutUnit(shadow.Spread.ResolveZoom(zoomFactor));
      auto shadowRadius = shadow.Blur.ResolveZoom(zoomFactor);

      if (shadowOffset.IsZero() && !shadowRadius && !shadowSpread)
      {
        continue;
      }

      auto shadowColor = style.ColorResolvingCurrentColor(shadow.Color);

      auto shouldInflateBorderRect = [&]()
      {
        if (!hasOpaqueBackground)
        {
          return false;
        }

        // FIXME: The function to decide on the policy based on the transform should be a named function.
        // FIXME: It's not clear if this check is right. What about integral scale factors?
        auto transform = context.GetTransform();
        if (transform.A() != 1 || (transform.D() != 1 && transform.D() != -1) || transform.B()
            || transform.C())
        {
          return true;
        }

        return false;
      };

      if (!css::computed::IsInset(shadow))
      {
        auto shadowShape = [&]
        {
          if (!shadowSpread)
          {
            return borderShape;
          }

          if (shadowSpread > 0)
          {
            auto spreadRect = paintRect;
            spreadRect.Inflate(shadowSpread);
            return BorderShape::ShapeForOutsetRect(style, paintRect, spreadRect, {}, closedEdges);
          }

          auto spreadRect = paintRect;
          auto inflateX = std::max(shadowSpread, -paintRect.Width() / 2);
          auto inflateY = std::max(shadowSpread, -paintRect.Height() / 2);
          spreadRect.Inflate(LayoutSize {inflateX, inflateY});
          return BorderShape::ShapeForInsetRect(style, paintRect, spreadRect /* , closedEdges*/);
        }();

        if (shadowShape.IsEmpty())
        {
          continue;
        }

        // If the box is opaque, it is unnecessary to clip it out. However, doing so saves time
        // when painting the shadow. On the other hand, it introduces subpixel gaps along the
        // corners. Those are avoided by insetting the clipping path by one pixel.
        auto adjustedBorderShape = borderShape;
        if (shouldInflateBorderRect())
        {
          adjustedBorderShape.Inflate(-1_lu);
        }

        auto shadowRect = paintRect;
        shadowRect.Inflate(shadowPaintingExtent + shadowSpread);
        shadowRect.Move(shadowOffset);

        if (!closedEdges.Left())
        {
          shadowRect.ShiftXEdgeTo(paintRect.X());
        }

        if (!closedEdges.Top())
        {
          shadowRect.ShiftYEdgeTo(paintRect.Y());
        }

        if (!closedEdges.Right())
        {
          shadowRect.ShiftMaxXEdgeTo(paintRect.MaxX());
        }

        if (!closedEdges.Bottom())
        {
          shadowRect.ShiftMaxYEdgeTo(paintRect.MaxY());
        }

        auto pixelSnappedShadowRect = SnapRectToDevicePixels(shadowRect, deviceScaleFactor);

        GraphicsContextStateSaver stateSaver(context);
        context.Clip(pixelSnappedShadowRect);

        // Move the fill just outside the clip, adding at least 1 pixel of separation so that the fill does
        // not bleed in (due to antialiasing) if the context is transformed.
        LayoutUnit xOffset = paintRect.Width() + std::max<LayoutUnit>(0, shadowOffset.Width())
                             + shadowPaintingExtent + 2 * shadowSpread + LayoutUnit(1);
        LayoutSize extraOffset(xOffset.Ceil(), 0);
        shadowOffset -= extraOffset;
        shadowShape.Move(extraOffset);

        auto pixelSnappedFillRect = shadowShape.SnappedOuterRect(deviceScaleFactor);

        LayoutPoint shadowRectOrigin = shadowShape.BorderRect().Location() + shadowOffset;
        PointF snappedShadowOrigin = PointF(RoundToDevicePixel(shadowRectOrigin.X(), deviceScaleFactor),
                                            RoundToDevicePixel(shadowRectOrigin.Y(), deviceScaleFactor));
        SizeF snappedShadowOffset = snappedShadowOrigin - pixelSnappedFillRect.Location();

        context.SetDropShadow({.Offset = snappedShadowOffset,
                               .BlurRadius = {shadowRadius, shadowRadius},
                               .Colour = shadowColor.ToColourTypeLossy<SRGBA<uint8>>()});

        adjustedBorderShape.ClipOutOuterShape(context, deviceScaleFactor);

        if (hasBorderRadius)
        {
          auto influenceShape = BorderShape::ShapeForBorderRect(style, shadowRect);
          auto influenceRadii = influenceShape.Radii();
          influenceRadii.Expand(2 * shadowPaintingExtent + shadowSpread);
          influenceShape.SetRadii(influenceRadii);

          if (influenceShape.OuterShapeContains(dirtyRect))
          {
            context.FillRect(shadowShape.SnappedOuterRect(deviceScaleFactor), Colour::black);
          }
          else
          {
            shadowShape.FillOuterShape(context, Colour::black, deviceScaleFactor);
          }
        }
        else
        {
          context.FillRect(pixelSnappedFillRect, Colour::black);
        }
      }
      else
      {
        // Inset shadow.
        auto borderWidthsWithSpread = borderShape.BorderWidths() + RectEdges<LayoutUnit> {shadowSpread};

        auto outerRectExpandedToObscureOpenEdges = paintRect;

        auto shadowInfluence = shadowPaintingExtent + shadowSpread;
        if (!closedEdges.Left())
        {
          outerRectExpandedToObscureOpenEdges.ShiftXEdgeBy(
            -(std::max<LayoutUnit>(shadowOffset.Width(), 0) + shadowInfluence));
        }
        if (!closedEdges.Top())
        {
          outerRectExpandedToObscureOpenEdges.ShiftYEdgeBy(
            -(std::max<LayoutUnit>(shadowOffset.Height(), 0) + shadowInfluence));
        }
        if (!closedEdges.Right())
        {
          outerRectExpandedToObscureOpenEdges.SetWidth(outerRectExpandedToObscureOpenEdges.Width()
                                                       - std::min<LayoutUnit>(shadowOffset.Width(), 0)
                                                       + shadowInfluence);
        }
        if (!closedEdges.Bottom())
        {
          outerRectExpandedToObscureOpenEdges.SetHeight(outerRectExpandedToObscureOpenEdges.Height()
                                                        - std::min<LayoutUnit>(shadowOffset.Height(), 0)
                                                        + shadowInfluence);
        }

        auto shapeForInnerHole =
          BorderShape(outerRectExpandedToObscureOpenEdges, borderWidthsWithSpread, borderShape.Radii());
        if (shapeForInnerHole.SnappedInnerRect(deviceScaleFactor).IsEmpty())
        {
          shapeForInnerHole.FillOuterShape(context, shadowColor, deviceScaleFactor);
          continue;
        }

        auto areaCastingShadowInHole = [](const LayoutRect &holeRect, LayoutUnit shadowExtent,
                                          LayoutUnit shadowSpread, const LayoutSize &shadowOffset)
        {
          auto bounds = holeRect;
          bounds.Inflate(shadowExtent);

          if (shadowSpread < 0)
          {
            bounds.Inflate(-shadowSpread);
          }

          LayoutRect offsetBounds = bounds;
          offsetBounds.Move(-shadowOffset);
          return UnionRect(bounds, offsetBounds);
        };

        auto fillColor = shadowColor.OpaqueColour();
        auto shadowCastingRect = areaCastingShadowInHole(borderShape.InnerEdgeRect(), shadowPaintingExtent,
                                                         shadowSpread, shadowOffset);

        GraphicsContextStateSaver stateSaver(context);

        borderShape.ClipToInnerShape(context, deviceScaleFactor);

        LayoutUnit xOffset = 2 * paintRect.Width() + std::max<LayoutUnit>(0, shadowOffset.Width())
                             + shadowPaintingExtent - 2 * shadowSpread + LayoutUnit(1);
        LayoutSize extraOffset(xOffset.Ceil(), 0);

        context.Translate(SizeF(extraOffset));
        shadowOffset -= extraOffset;

        auto snappedShadowOffset = RoundSizeToDevicePixels(shadowOffset, deviceScaleFactor);
        context.SetDropShadow({.Offset = snappedShadowOffset,
                               .BlurRadius = {shadowRadius, shadowRadius},
                               .Colour = shadowColor.ToColourTypeLossy<SRGBA<uint8>>()});

        shapeForInnerHole.FillRectWithInnerHoleShape(context, shadowCastingRect, fillColor,
                                                     deviceScaleFactor);
      }
    }
  }
}
