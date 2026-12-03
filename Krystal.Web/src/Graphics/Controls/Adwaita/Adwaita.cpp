/*
 * Copyright (C) 2015, 2020 Igalia S.L.
 * Copyright (C) 2023 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Sony Interactive Entertainment Inc.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Graphics/Controls/Adwaita/Adwaita.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContextStateSaver.hpp"
#include "Krystal.Web/Graphics/Paths/Path.hpp"

namespace krys::web::adwaita
{
  namespace
  {
    KRYS_NODISCARD float GetRectRadius(const RectF &rect, int32 offset) noexcept
    {
      return (std::min(rect.Width(), rect.Height()) + offset) / 2;
    }
  }

  void PaintFocus(GraphicsContext &graphicsContext, const RectF &rect, int32 offset, const Colour &color,
                  PaintRounded rounded) noexcept
  {
    RectF focusRect = rect;
    focusRect.Inflate(static_cast<float>(offset));
    float radius = (rounded == PaintRounded::Yes) ? GetRectRadius(rect, offset) : 2;
    Path path;
    path.AddRoundedRect(focusRect, {radius, radius});
    PaintFocus(graphicsContext, path, color);
  }

  void PaintFocus(GraphicsContext &graphicsContext, const Path &path, const Colour &color) noexcept
  {
    GraphicsContextStateSaver stateSaver(graphicsContext);

    graphicsContext.BeginTransparencyLayer(color.AlphaAsFloat());
    // Since we cut off a half of it by erasing the rect contents, and half
    // of the stroke ends up inside that area, it needs to be twice as thick.
    graphicsContext.SetStrokeThickness(FocusLineWidth * 2);
    graphicsContext.SetLineCap(LineCap::Round);
    graphicsContext.SetLineJoin(LineJoin::Round);
    graphicsContext.SetStrokeColor(color.OpaqueColour());
    graphicsContext.StrokePath(path);
    graphicsContext.SetFillRule(WindRule::NonZero);
    graphicsContext.SetCompositeOperation(CompositeOperator::Clear);
    graphicsContext.FillPath(path);
    graphicsContext.SetCompositeOperation(CompositeOperator::SourceOver);
    graphicsContext.EndTransparencyLayer();
  }

  void PaintFocus(GraphicsContext &graphicsContext, Span<const RectF> rects, const Colour &color,
                  PaintRounded rounded) noexcept
  {
    Path path;
    for (const auto &rect : rects)
    {
      float radius = (rounded == PaintRounded::Yes) ? GetRectRadius(rect, 0) : 2;
      path.AddRoundedRect(rect, {radius, radius});
    }
    PaintFocus(graphicsContext, path, color);
  }

  void PaintArrow(GraphicsContext &graphicsContext, const RectF &rect, ArrowDirection direction,
                  bool useDarkAppearance) noexcept
  {
    auto offset = rect.Location();
    float size;
    if (rect.Width() > rect.Height())
    {
      size = rect.Height();
      offset.Move((rect.Width() - size) / 2, 0);
    }
    else
    {
      size = rect.Width();
      offset.Move(0, (rect.Height() - size) / 2);
    }
    float zoomFactor = size / ArrowSize;
    auto transform = [&](PointF point)
    {
      point.Scale(zoomFactor);
      point.MoveBy(offset);
      return point;
    };
    Path path;
    switch (direction)
    {
      case ArrowDirection::Down:
        path.MoveTo(transform({3, 6}));
        path.AddLineTo(transform({13, 6}));
        path.AddLineTo(transform({8, 11}));
        break;
      case ArrowDirection::Up:
        path.MoveTo(transform({3, 10}));
        path.AddLineTo(transform({8, 5}));
        path.AddLineTo(transform({13, 10}));
        break;
    }
    path.CloseSubpath();

    graphicsContext.SetFillColor(useDarkAppearance ? ArrowColorDark : ArrowColorLight);
    graphicsContext.FillPath(path);
  }

  namespace
  {
    KRYS_NODISCARD Colour &AccentColorStorage() noexcept
    {
      static Colour accentColor {SRGBA<uint8> {52, 132, 228}};
      return accentColor;
    }
  }

  Colour SystemAccentColor() noexcept
  {
    return AccentColorStorage();
  }

  void SetSystemAccentColor(const Colour &color) noexcept
  {
    AccentColorStorage() = color;
  }

  Colour SystemFocusRingColor() noexcept
  {
    return FocusColor(SystemAccentColor());
  }
}
