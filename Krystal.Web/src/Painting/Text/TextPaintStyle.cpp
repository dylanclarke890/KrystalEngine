/*
 * Copyright (C) 2013 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Painting/Text/TextPaintStyle.hpp"
#include "Krystal.Colour/ColourLuminance.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"

namespace krys::web
{
  TextPaintStyle::TextPaintStyle(const Colour &color) noexcept : FillColor(color), StrokeColor(color)
  {
  }

  bool TextPaintStyle::operator==(const TextPaintStyle &other) const noexcept
  {
    return FillColor == other.FillColor && StrokeColor == other.StrokeColor
           && EmphasisMarkColor == other.EmphasisMarkColor && StrokeWidth == other.StrokeWidth
           && PaintOrder == other.PaintOrder && Join == other.Join && Cap == other.Cap
           && MiterLimit == other.MiterLimit;
  }

  bool TextColorIsLegibleAgainstBackgroundColor(const Colour &textColor,
                                                const Colour &backgroundColor) noexcept
  {
    // Uses the WCAG 2.0 definition of legibility: a contrast ratio of 4.5:1 or greater.
    // https://www.w3.org/TR/WCAG20/#visual-audio-contrast-contrast
    return ContrastRatio(textColor, backgroundColor) >= 4.5;
  }

  void UpdateGraphicsContext(GraphicsContext &context, const TextPaintStyle &paintStyle,
                             FillColorType fillColorType) noexcept
  {
    TextDrawingModeFlags mode = context.GetTextDrawingMode();
    TextDrawingModeFlags newMode = mode;
    if (paintStyle.StrokeWidth > 0 && paintStyle.StrokeColor.IsVisible())
    {
      newMode.Add(TextDrawingMode::Stroke);
    }
    if (mode != newMode)
    {
      context.SetTextDrawingMode(newMode);
      mode = newMode;
    }

    Colour fillColor =
      fillColorType == UseEmphasisMarkColor ? paintStyle.EmphasisMarkColor : paintStyle.FillColor;
    if (mode.contains(TextDrawingMode::Fill) && (fillColor != context.FillColor()))
    {
      context.SetFillColor(fillColor);
    }

    if (mode.contains(TextDrawingMode::Stroke))
    {
      if (paintStyle.StrokeColor != context.StrokeColor())
      {
        context.SetStrokeColor(paintStyle.StrokeColor);
      }
      if (paintStyle.StrokeWidth != context.StrokeThickness())
      {
        context.SetStrokeThickness(paintStyle.StrokeWidth);
      }
      context.SetLineJoin(paintStyle.Join);
      context.SetLineCap(paintStyle.Cap);
      if (paintStyle.Join == LineJoin::Miter)
      {
        context.SetMiterLimit(paintStyle.MiterLimit);
      }
    }
  }
}
