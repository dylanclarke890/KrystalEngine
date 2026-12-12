/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above
 *    copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials
 *    provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#include "Krystal.Web/Rendering/Painting/BorderShape.hpp"
#include "Krystal.Maths/Geometry/RoundedRect.hpp"
#include "Krystal.Web/Css/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/Css/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

namespace krys::web
{
  namespace
  {
    void ClearRadiiOfOpenEdges(LayoutRoundedRectRadii &radii, RectEdges<bool> closedEdges) noexcept
    {
      if (!closedEdges.Top())
      {
        radii.SetTopLeft({});
        radii.SetTopRight({});
      }
      if (!closedEdges.Right())
      {
        radii.SetTopRight({});
        radii.SetBottomRight({});
      }
      if (!closedEdges.Bottom())
      {
        radii.SetBottomRight({});
        radii.SetBottomLeft({});
      }
      if (!closedEdges.Left())
      {
        radii.SetBottomLeft({});
        radii.SetTopLeft({});
      }
    }
  }

  BorderShape BorderShape::ShapeForBorderRect(const css::ComputedStyle &style, const LayoutRect &borderRect,
                                              RectEdges<bool> closedEdges) noexcept
  {
    auto borderWidths = RectEdges<LayoutUnit> {
      css::Evaluate<LayoutUnit>(style.BorderTopWidth(), style.UsedZoomForLength()),
      css::Evaluate<LayoutUnit>(style.BorderRightWidth(), style.UsedZoomForLength()),
      css::Evaluate<LayoutUnit>(style.BorderBottomWidth(), style.UsedZoomForLength()),
      css::Evaluate<LayoutUnit>(style.BorderLeftWidth(), style.UsedZoomForLength()),
    };
    return ShapeForBorderRect(style, borderRect, borderWidths, closedEdges);
  }

  BorderShape BorderShape::ShapeForBorderRect(const css::ComputedStyle &style, const LayoutRect &borderRect,
                                              const RectEdges<LayoutUnit> &overrideBorderWidths,
                                              RectEdges<bool> closedEdges) noexcept
  {
    // top, right, bottom, left.
    auto usedBorderWidths = RectEdges<LayoutUnit> {
      LayoutUnit(closedEdges.Top() ? overrideBorderWidths.Top() : 0_lu),
      LayoutUnit(closedEdges.Right() ? overrideBorderWidths.Right() : 0_lu),
      LayoutUnit(closedEdges.Bottom() ? overrideBorderWidths.Bottom() : 0_lu),
      LayoutUnit(closedEdges.Left() ? overrideBorderWidths.Left() : 0_lu),
    };

    if (css::computed::HasBorderRadius(style))
    {
      auto radii = css::Evaluate<LayoutRoundedRectRadii>(style.BorderRadii(), borderRect.Size(),
                                                         style.UsedZoomForLength());
      radii.Scale(CalcBorderRadiiConstraintScaleFor(borderRect, radii));

      ClearRadiiOfOpenEdges(radii, closedEdges);

      if (!radii.AreRenderableInRect(borderRect))
      {
        radii.MakeRenderableInRect(borderRect);
      }

      return BorderShape {borderRect, usedBorderWidths, radii};
    }

    return BorderShape {borderRect, usedBorderWidths};
  }

  BorderShape BorderShape::ShapeForOutsetRect(const css::ComputedStyle &style, const LayoutRect &borderRect,
                                              const LayoutRect &outlineBoxRect,
                                              const RectEdges<LayoutUnit> &outlineWidths,
                                              RectEdges<bool> closedEdges) noexcept
  {
    // top, right, bottom, left.
    auto usedOutlineWidths = RectEdges<LayoutUnit> {
      LayoutUnit(closedEdges.Top() ? outlineWidths.Top() : 0_lu),
      LayoutUnit(closedEdges.Right() ? outlineWidths.Right() : 0_lu),
      LayoutUnit(closedEdges.Bottom() ? outlineWidths.Bottom() : 0_lu),
      LayoutUnit(closedEdges.Left() ? outlineWidths.Left() : 0_lu),
    };

    if (css::computed::HasBorderRadius(style))
    {
      auto radii = css::Evaluate<LayoutRoundedRectRadii>(style.BorderRadii(), borderRect.Size(),
                                                         style.UsedZoomForLength());

      auto leftOutset = std::max(borderRect.X() - outlineBoxRect.X(), 0_lu);
      auto topOutset = std::max(borderRect.Y() - outlineBoxRect.Y(), 0_lu);
      auto rightOutset = std::max(outlineBoxRect.MaxX() - borderRect.MaxX(), 0_lu);
      auto bottomOutset = std::max(outlineBoxRect.MaxY() - borderRect.MaxY(), 0_lu);

      radii.Expand(topOutset, bottomOutset, leftOutset, rightOutset);

      ClearRadiiOfOpenEdges(radii, closedEdges);

      if (!radii.AreRenderableInRect(outlineBoxRect))
      {
        radii.MakeRenderableInRect(outlineBoxRect);
      }

      return BorderShape {outlineBoxRect, usedOutlineWidths, radii};
    }

    return BorderShape {outlineBoxRect, usedOutlineWidths};
  }

  BorderShape BorderShape::ShapeForInsetRect(const css::ComputedStyle &style, const LayoutRect &borderRect,
                                             const LayoutRect &insetRect) noexcept
  {
    if (css::computed::HasBorderRadius(style))
    {
      auto radii = css::Evaluate<LayoutRoundedRectRadii>(style.BorderRadii(), borderRect.Size(),
                                                         style.UsedZoomForLength());

      auto leftInset = std::max(insetRect.X() - borderRect.X(), 0_lu);
      auto topInset = std::max(insetRect.Y() - borderRect.Y(), 0_lu);
      auto rightInset = std::max(borderRect.MaxX() - insetRect.MaxX(), 0_lu);
      auto bottomInset = std::max(borderRect.MaxY() - insetRect.MaxY(), 0_lu);

      auto insetWidths = RectEdges<LayoutUnit> {topInset, rightInset, bottomInset, leftInset};
      auto roundedRect = LayoutRoundedRect {borderRect, radii};

      auto insetRoundedRect = ComputeInnerEdgeRoundedRect(roundedRect, insetWidths);

      return BorderShape {insetRect, RectEdges<LayoutUnit> {}, insetRoundedRect.GetRadii()};
    }

    return BorderShape {insetRect, RectEdges<LayoutUnit> {}};
  }

  BorderShape::BorderShape(const LayoutRect &borderRect, const RectEdges<LayoutUnit> &borderWidths) noexcept
      : _borderRect(borderRect), _innerEdgeRect(ComputeInnerEdgeRoundedRect(_borderRect, borderWidths)),
        _borderWidths(borderWidths)
  {
  }

  BorderShape::BorderShape(const LayoutRect &borderRect, const RectEdges<LayoutUnit> &borderWidths,
                           const LayoutRoundedRectRadii &radii) noexcept
      : _borderRect(borderRect, radii),
        _innerEdgeRect(ComputeInnerEdgeRoundedRect(_borderRect, borderWidths)), _borderWidths(borderWidths)
  {
    // The caller should have adjusted the radii already.
    krys_debug_assert(_borderRect.IsRenderable());
  }

  BorderShape BorderShape::ShapeWithBorderWidths(const RectEdges<LayoutUnit> &borderWidths) const noexcept
  {
    return BorderShape(_borderRect.Rect(), borderWidths, _borderRect.GetRadii());
  }

  LayoutRoundedRect BorderShape::DeprecatedRoundedRect() const noexcept
  {
    return _borderRect;
  }

  LayoutRoundedRect BorderShape::DeprecatedInnerRoundedRect() const noexcept
  {
    return _innerEdgeRect;
  }

  RoundedRect BorderShape::DeprecatedPixelSnappedRoundedRect(float deviceScaleFactor) const noexcept
  {
    return _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
  }

  RoundedRect BorderShape::DeprecatedPixelSnappedInnerRoundedRect(float deviceScaleFactor) const noexcept
  {
    return _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
  }

  RectF BorderShape::SnappedOuterRect(float deviceScaleFactor) const noexcept
  {
    return SnapRectToDevicePixels(_borderRect.Rect(), deviceScaleFactor);
  }

  RectF BorderShape::SnappedInnerRect(float deviceScaleFactor) const noexcept
  {
    return SnapRectToDevicePixels(InnerEdgeRect(), deviceScaleFactor);
  }

  bool BorderShape::InnerShapeContains(const LayoutRect &rect) const noexcept
  {
    return _innerEdgeRect.Contains(rect);
  }

  bool BorderShape::OuterShapeContains(const LayoutRect &rect) const noexcept
  {
    return _borderRect.Contains(rect);
  }

  bool BorderShape::OuterShapeIsRectangular() const noexcept
  {
    return !_borderRect.IsRounded();
  }

  bool BorderShape::InnerShapeIsRectangular() const noexcept
  {
    return !_innerEdgeRect.IsRounded();
  }

  void BorderShape::Move(LayoutSize offset) noexcept
  {
    _borderRect.Move(offset);
    _innerEdgeRect.Move(offset);
  }

  void BorderShape::Inflate(LayoutUnit amount) noexcept
  {
    _borderRect.InflateWithRadii(amount);
    _innerEdgeRect = ComputeInnerEdgeRoundedRect(_borderRect, _borderWidths);
  }

  namespace
  {
    void AddRoundedRectToPath(const RoundedRect &roundedRect, Path &path) noexcept
    {
      if (roundedRect.IsRounded())
      {
        path.AddRoundedRect(roundedRect);
      }
      else
      {
        path.AddRect(roundedRect.Rect());
      }
    }
  }

  Path BorderShape::PathForOuterShape(float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    Path path;
    AddRoundedRectToPath(pixelSnappedRect, path);
    return path;
  }

  Path BorderShape::PathForInnerShape(float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    krys_debug_assert(pixelSnappedRect.IsRenderable());

    Path path;
    AddRoundedRectToPath(pixelSnappedRect, path);
    return path;
  }

  void BorderShape::AddOuterShapeToPath(Path &path, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    AddRoundedRectToPath(pixelSnappedRect, path);
  }

  void BorderShape::AddInnerShapeToPath(Path &path, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    krys_debug_assert(pixelSnappedRect.IsRenderable());
    AddRoundedRectToPath(pixelSnappedRect, path);
  }

  Path BorderShape::PathForBorderArea(float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedOuterRect = _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    auto pixelSnappedInnerRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);

    krys_debug_assert(pixelSnappedInnerRect.IsRenderable());

    Path path;
    AddRoundedRectToPath(pixelSnappedOuterRect, path);
    AddRoundedRectToPath(pixelSnappedInnerRect, path);
    return path;
  }

  void BorderShape::ClipToOuterShape(GraphicsContext &context, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    if (pixelSnappedRect.IsRounded())
    {
      context.ClipRoundedRect(pixelSnappedRect);
    }
    else
    {
      context.Clip(pixelSnappedRect.Rect());
    }
  }

  void BorderShape::ClipToInnerShape(GraphicsContext &context, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    krys_debug_assert(pixelSnappedRect.IsRenderable());
    if (pixelSnappedRect.IsRounded())
    {
      context.ClipRoundedRect(pixelSnappedRect);
    }
    else
    {
      context.Clip(pixelSnappedRect.Rect());
    }
  }

  void BorderShape::ClipOutOuterShape(GraphicsContext &context, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    if (pixelSnappedRect.IsEmpty())
    {
      return;
    }

    if (pixelSnappedRect.IsRounded())
    {
      context.ClipOutRoundedRect(pixelSnappedRect);
    }
    else
    {
      context.ClipOut(pixelSnappedRect.Rect());
    }
  }

  void BorderShape::ClipOutInnerShape(GraphicsContext &context, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    if (pixelSnappedRect.IsEmpty())
    {
      return;
    }

    if (pixelSnappedRect.IsRounded())
    {
      context.ClipOutRoundedRect(pixelSnappedRect);
    }
    else
    {
      context.ClipOut(pixelSnappedRect.Rect());
    }
  }

  void BorderShape::FillOuterShape(GraphicsContext &context, const Colour &color,
                                   float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _borderRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    if (pixelSnappedRect.IsRounded())
    {
      context.FillRoundedRect(pixelSnappedRect, color);
    }
    else
    {
      context.FillRect(pixelSnappedRect.Rect(), color);
    }
  }

  void BorderShape::FillInnerShape(GraphicsContext &context, const Colour &color,
                                   float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    krys_debug_assert(pixelSnappedRect.IsRenderable());
    if (pixelSnappedRect.IsRounded())
    {
      context.FillRoundedRect(pixelSnappedRect, color);
    }
    else
    {
      context.FillRect(pixelSnappedRect.Rect(), color);
    }
  }

  void BorderShape::FillRectWithInnerHoleShape(GraphicsContext &context, const LayoutRect &outerRect,
                                               const Colour &color, float deviceScaleFactor) const noexcept
  {
    auto pixelSnappedOuterRect = SnapRectToDevicePixels(outerRect, deviceScaleFactor);
    auto innerSnappedRoundedRect = _innerEdgeRect.PixelSnappedRoundedRectForPainting(deviceScaleFactor);
    krys_debug_assert(innerSnappedRoundedRect.IsRenderable());
    context.FillRectWithRoundedHole(pixelSnappedOuterRect, innerSnappedRoundedRect, color);
  }

  LayoutRoundedRect
    BorderShape::ComputeInnerEdgeRoundedRect(const LayoutRoundedRect &borderRoundedRect,
                                             const RectEdges<LayoutUnit> &borderWidths) noexcept
  {
    auto borderRect = borderRoundedRect.Rect();
    auto width = std::max(0_lu, borderRect.Width() - borderWidths.Left() - borderWidths.Right());
    auto height = std::max(0_lu, borderRect.Height() - borderWidths.Top() - borderWidths.Bottom());
    auto innerRect =
      LayoutRect {borderRect.X() + borderWidths.Left(), borderRect.Y() + borderWidths.Top(), width, height};

    auto innerEdgeRect = LayoutRoundedRect {innerRect};
    if (borderRoundedRect.IsRounded())
    {
      auto innerRadii = borderRoundedRect.GetRadii();
      innerRadii.Shrink(borderWidths.Top(), borderWidths.Bottom(), borderWidths.Left(), borderWidths.Right());
      innerEdgeRect.SetRadii(innerRadii);

      if (!innerEdgeRect.IsRenderable())
      {
        innerEdgeRect.AdjustRadii();
      }
    }

    return innerEdgeRect;
  }
}
