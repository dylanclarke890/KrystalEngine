/*
 * (C) 1999 Lars Knoll (knoll@kde.org)
 * (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2004-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/Painting/TextDecorationPainter.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/Html/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/Rendering/Painting/TextBoxPainter.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  KRYS_NODISCARD static LineStyle
    TextDecorationStyleToLineStyle(css::computed::TextDecorationStyle decorationStyle) noexcept
  {
    LineStyle lineStyle = LineStyle::Solid;
    switch (decorationStyle)
    {
      case css::computed::TextDecorationStyle::Solid:  lineStyle = LineStyle::Solid; break;
      case css::computed::TextDecorationStyle::Double: lineStyle = LineStyle::Double; break;
      case css::computed::TextDecorationStyle::Dotted: lineStyle = LineStyle::Dotted; break;
      case css::computed::TextDecorationStyle::Dashed: lineStyle = LineStyle::Dashed; break;
      case css::computed::TextDecorationStyle::Wavy:   lineStyle = LineStyle::Wavy; break;
    }

    return lineStyle;
  }

  static void AdjustLineToPixelBoundaries(PointF &p1, PointF &p2, float strokeWidth,
                                          LineStyle lineStyle) noexcept
  {
    // For odd widths, we add in 0.5 to the appropriate x/y so that the float arithmetic
    // works out. For example, with a border width of 3, we are passed (y1+y2)/2, e.g.,
    // (50+53)/2 = 103/2 = 51 when we want 51.5. It is always true that an even width gave
    // us a perfect position, but an odd width gave us a position that is off by exactly 0.5.
    if (lineStyle == LineStyle::Dotted || lineStyle == LineStyle::Dashed)
    {
      if (p1.X() == p2.X())
      {
        p1.SetY(p1.Y() + strokeWidth);
        p2.SetY(p2.Y() - strokeWidth);
      }
      else
      {
        p1.SetX(p1.X() + strokeWidth);
        p2.SetX(p2.X() - strokeWidth);
      }
    }

    if (static_cast<int32>(strokeWidth) % 2)
    {
      if (p1.X() == p2.X())
      {
        // We're a vertical line. Adjust our x.
        p1.SetX(p1.X() + 0.5f);
        p2.SetX(p2.X() + 0.5f);
      }
      else
      {
        // We're a horizontal line. Adjust our y.
        p1.SetY(p1.Y() + 0.5f);
        p2.SetY(p2.Y() + 0.5f);
      }
    }
  }

  /*
   * Draw one cubic Bezier curve and repeat the same pattern along the the decoration's axis.
   * The start point (p1), controlPoint1, controlPoint2 and end point (p2) of the Bezier curve
   * form a diamond shape:
   *
   *                              step
   *                         |-----------|
   *
   *                   controlPoint1
   *                         +
   *
   *
   *                  . .
   *                .     .
   *              .         .
   * (x1, y1) p1 +           .            + p2 (x2, y2) - <--- Decoration's axis
   *                          .         .               |
   *                            .     .                 |
   *                              . .                   | controlPointDistance
   *                                                    |
   *                                                    |
   *                         +                          -
   *                   controlPoint2
   *
   *             |-----------|
   *                 step
   */
  static void StrokeWavyTextDecoration(GraphicsContext &context, const RectF &rect, bool isPrinting,
                                       WavyStrokeParameters wavyStrokeParameters,
                                       LineStyle lineStyle) noexcept
  {
    if (rect.IsEmpty() || !wavyStrokeParameters.Step)
    {
      return;
    }

    // 1. Calculate the endpoints.
    PointF p1 = rect.MinXMinYCorner();
    PointF p2 = rect.MaxXMinYCorner();

    // Extent the wavy line before and after the text so it can cover the whole length.
    p1.SetX(p1.X() - 2 * wavyStrokeParameters.Step);
    p2.SetX(p2.X() + 2 * wavyStrokeParameters.Step);

    AdjustLineToPixelBoundaries(p1, p2, rect.Height(), context.GetLineStyle());

    krys_debug_assert(p1.Y() == p2.Y());
    float x1 = std::min(p1.X(), p2.X());
    float x2 = std::max(p1.X(), p2.X());

    // Ensure the wavy underline path will not have too many segments.
    constexpr uint32 maxTextDecorationWaves = 1'024;
    if (wavyStrokeParameters.Step < 1 || (x2 - x1) / (2 * wavyStrokeParameters.Step) > maxTextDecorationWaves)
    {
      context.DrawLineForText(rect, isPrinting, false, lineStyle);
      return;
    }

    // 2. Contruct the wavy underline path.
    float yAxis = p1.Y();
    PointF controlPoint1(0, yAxis + wavyStrokeParameters.ControlPointDistance);
    PointF controlPoint2(0, yAxis - wavyStrokeParameters.ControlPointDistance);

    Path path;
    path.MoveTo(p1);

    for (double x = x1; x + 2 * wavyStrokeParameters.Step <= x2;)
    {
      controlPoint1.SetX(static_cast<float>(x + wavyStrokeParameters.Step));
      controlPoint2.SetX(static_cast<float>(x + wavyStrokeParameters.Step));
      x += 2 * wavyStrokeParameters.Step;
      path.AddBezierCurveTo(controlPoint1, controlPoint2, PointF(static_cast<float>(x), yAxis));
    }

    // Offset the bounds and set extra height to ensure the whole wavy line is covered.
    auto bounds = rect;
    bounds.InflateY(wavyStrokeParameters.ControlPointDistance);

    // 3. Draw the wavy underline path and clip the extra wavy line added before.
    GraphicsContextStateSaver stateSaver(context);
    context.Clip(bounds);

    context.SetShouldAntialias(true);
    context.SetStrokeThickness(rect.Height());
    context.StrokePath(path);
  }

  bool TextDecorationPainter::Styles::operator==(const Styles &other) const noexcept
  {
    return Underline.DecorationColor == other.Underline.DecorationColor
           && Overline.DecorationColor == other.Overline.DecorationColor
           && Linethrough.DecorationColor == other.Linethrough.DecorationColor
           && Underline.DecorationStyle == other.Underline.DecorationStyle
           && Overline.DecorationStyle == other.Overline.DecorationStyle
           && Linethrough.DecorationStyle == other.Linethrough.DecorationStyle;
  }

  TextDecorationPainter::TextDecorationPainter(GraphicsContext &context, const FontCascade &font,
                                               const css::computed::TextShadow &shadow, bool isPrinting,
                                               WritingMode writingMode) noexcept
      : _context(context), _isPrinting(isPrinting), _writingMode(writingMode), _shadow(shadow), _font(font)
  {
  }

  // Paint text-shadow, underline, overline
  void
    TextDecorationPainter::PaintBackgroundDecorations(const css::ComputedStyle &style, const TextRun &textRun,
                                                      const BackgroundDecorationGeometry &decorationGeometry,
                                                      css::computed::TextDecorationLine decorationType,
                                                      const Styles &decorationStyle) noexcept
  {
    using Flag = css::computed::TextDecorationLine::Flag;

    auto paintDecoration = [&](Flag decoration, css::computed::TextDecorationStyle underlineStyle,
                               const Colour &color, const RectF &rect)
    {
      _context.SetStrokeColor(color);

      auto lineStyle = TextDecorationStyleToLineStyle(underlineStyle);

      if (underlineStyle == css::computed::TextDecorationStyle::Wavy)
      {
        StrokeWavyTextDecoration(_context, rect, _isPrinting, decorationGeometry.WavyParameters, lineStyle);
      }
      else if (decoration == Flag::Underline || decoration == Flag::Overline)
      {
        if ((style.TextDecorationSkipInk() == css::computed::TextDecorationSkipInk::Auto
             || style.TextDecorationSkipInk() == css::computed::TextDecorationSkipInk::All)
            && !_writingMode.IsVerticalTypographic())
        {
          if (!_context.PaintingDisabled())
          {
            auto underlineBoundingBox = _context.ComputeUnderlineBoundsForText(rect, _isPrinting);
            auto intersections = _font.LineSegmentsForIntersectionsWithRect(
              textRun, decorationGeometry.TextOrigin, underlineBoundingBox);
            if (!intersections.empty())
            {
              auto dilationAmount =
                std::min(underlineBoundingBox.Height(), style.MetricsOfPrimaryFont().Height() / 5);
              auto boundaries =
                DifferenceWithDilation({0, rect.Width()}, krys::move(intersections), dilationAmount);
              // We don't use underlineBoundingBox here because drawLinesForText() will run
              // computeUnderlineBoundsForText() internally.
              _context.DrawLinesForText(rect.Location(), rect.Height(), boundaries, _isPrinting,
                                        underlineStyle == css::computed::TextDecorationStyle::Double,
                                        lineStyle);
            }
            else
            {
              _context.DrawLineForText(
                rect, _isPrinting, underlineStyle == css::computed::TextDecorationStyle::Double, lineStyle);
            }
          }
        }
        else
        {
          // FIXME: Need to support text-decoration-skip: none.
          _context.DrawLineForText(rect, _isPrinting,
                                   underlineStyle == css::computed::TextDecorationStyle::Double, lineStyle);
        }
      }
      else
      {
        krys_debug_assert(false);
      }
    };

    auto areLinesOpaque =
      !_isPrinting && (!decorationType.HasUnderline() || decorationStyle.Underline.DecorationColor.IsOpaque())
      && (!decorationType.HasOverline() || decorationStyle.Overline.DecorationColor.IsOpaque())
      && (!decorationType.HasLineThrough() || decorationStyle.Linethrough.DecorationColor.IsOpaque());

    float extraOffset = 0.f;
    auto boxOrigin = decorationGeometry.BoxOrigin;
    bool clipping = _shadow.size() > 1 && !areLinesOpaque;
    if (clipping)
    {
      auto clipRect =
        RectF {boxOrigin, SizeF {decorationGeometry.TextBoxWidth, decorationGeometry.ClippingOffset}};
      const auto &zoomFactor = style.UsedZoomForLength();
      for (const auto &shadow : _shadow)
      {
        auto shadowExtent = css::computed::PaintingExtent(shadow, zoomFactor);
        auto shadowRect = clipRect;
        shadowRect.Inflate(shadowExtent);
        auto shadowOffset = TextBoxPainter::RotateShadowOffset(shadow.Location, _writingMode, zoomFactor);
        shadowRect.Move(shadowOffset);
        clipRect.Unite(shadowRect);
        extraOffset =
          std::max(extraOffset, std::max(0.f, shadowOffset.Height()) + static_cast<float>(shadowExtent));
      }
      _context.Save();
      _context.Clip(clipRect);
      extraOffset += decorationGeometry.ClippingOffset;
      boxOrigin.Move(0.f, extraOffset);
    }

    // These decorations should match the visual overflows computed in visualOverflowForDecorations().
    auto underlineRect =
      RectF {boxOrigin, SizeF {decorationGeometry.TextBoxWidth, decorationGeometry.TextDecorationThickness}};
    auto overlineRect = underlineRect;
    if (decorationType.HasUnderline())
    {
      underlineRect.Move(0.f, decorationGeometry.UnderlineOffset);
    }
    if (decorationType.HasOverline())
    {
      overlineRect.Move(0.f, decorationGeometry.OverlineOffset);
    }

    auto draw = [&](const css::computed::SingleTextShadow *shadow)
    {
      if (decorationType.HasUnderline() && !underlineRect.IsEmpty())
      {
        paintDecoration(Flag::Underline, decorationStyle.Underline.DecorationStyle,
                        decorationStyle.Underline.DecorationColor, underlineRect);
      }
      if (decorationType.HasOverline() && !overlineRect.IsEmpty())
      {
        paintDecoration(Flag::Overline, decorationStyle.Overline.DecorationStyle,
                        decorationStyle.Overline.DecorationColor, overlineRect);
      }
      // We only want to paint the shadow, hence the transparent color, not the actual line-through,
      // which will be painted in paintForegroundDecorations().
      if (shadow && decorationType.HasLineThrough())
      {
        PaintLineThrough({boxOrigin, decorationGeometry.TextBoxWidth,
                          decorationGeometry.TextDecorationThickness, decorationGeometry.LinethroughCenter,
                          decorationGeometry.WavyParameters},
                         Colour::transparentBlack, decorationStyle);
      }
    };

    if (_shadow.IsNone())
    {
      draw(nullptr);
    }
    else
    {
      const auto &zoomFactor = style.UsedZoomForLength();
      for (const auto &shadow : _shadow)
      {
        if (&shadow == &_shadow.back())
        {
          // The last set of lines paints normally inside the clip.
          boxOrigin.Move(0, -extraOffset);
          extraOffset = 0;
        }
        auto shadowColor = style.ColorResolvingCurrentColor(shadow.Color);

        auto shadowOffset = TextBoxPainter::RotateShadowOffset(shadow.Location, _writingMode, zoomFactor);
        shadowOffset.Expand(0, -extraOffset);
        const float blur = shadow.Blur.ResolveZoom(zoomFactor);
        _context.SetDropShadow({.Offset = shadowOffset,
                                .BlurRadius = {blur, blur},
                                .Colour = shadowColor.ToColourTypeLossy<SRGBA<uint8>>()});

        draw(&shadow);
      }
    }

    if (clipping)
    {
      _context.Restore();
    }
    else if (!_shadow.IsNone())
    {
      _context.ClearDropShadow();
    }
  }

  void TextDecorationPainter::PaintForegroundDecorations(
    const ForegroundDecorationGeometry &foregroundDecorationGeometry, const Styles &decorationStyle) noexcept
  {
    PaintLineThrough(foregroundDecorationGeometry, decorationStyle.Linethrough.DecorationColor,
                     decorationStyle);
  }

  void
    TextDecorationPainter::PaintLineThrough(const ForegroundDecorationGeometry &foregroundDecorationGeometry,
                                            const Colour &color, const Styles &decorationStyle) noexcept
  {
    auto rect = RectF {foregroundDecorationGeometry.BoxOrigin,
                       SizeF {foregroundDecorationGeometry.TextBoxWidth,
                              foregroundDecorationGeometry.TextDecorationThickness}};
    rect.Move(0.f, foregroundDecorationGeometry.LinethroughCenter);

    _context.SetStrokeColor(color);

    css::computed::TextDecorationStyle linethroughStyle = decorationStyle.Linethrough.DecorationStyle;
    auto lineStyle = TextDecorationStyleToLineStyle(linethroughStyle);

    if (linethroughStyle == css::computed::TextDecorationStyle::Wavy)
    {
      StrokeWavyTextDecoration(_context, rect, _isPrinting, foregroundDecorationGeometry.WavyParameters,
                               lineStyle);
    }
    else
    {
      _context.DrawLineForText(rect, _isPrinting,
                               linethroughStyle == css::computed::TextDecorationStyle::Double, lineStyle);
    }
  }

  KRYS_NODISCARD static bool IsAnchor(const Node *node) noexcept
  {
    auto *element = DynamicDowncast<HTMLElement>(node);
    return element && Is<HTMLAnchorElement>(*element);
  }

  static void CollectStylesForRenderer(TextDecorationPainter::Styles &result, const RenderObject &renderer,
                                       css::computed::TextDecorationLine remainingDecorations,
                                       bool firstLineStyle, EnumSet<PaintBehavior> paintBehavior) noexcept
  {
    using Flag = css::computed::TextDecorationLine::Flag;

    auto extractDecorations =
      [&](const css::ComputedStyle &style, css::computed::TextDecorationLine decorations)
    {
      if (!decorations.ContainsAny({Flag::Underline, Flag::Overline, Flag::LineThrough}))
      {
        return;
      }

      auto color = TextDecorationPainter::DecorationColor(style, paintBehavior);
      auto decorationStyle = style.TextDecorationStyle();

      if (decorations.HasUnderline())
      {
        remainingDecorations.Remove(Flag::Underline);
        result.Underline.DecorationColor = color;
        result.Underline.DecorationStyle = decorationStyle;
      }
      if (decorations.HasOverline())
      {
        remainingDecorations.Remove(Flag::Overline);
        result.Overline.DecorationColor = color;
        result.Overline.DecorationStyle = decorationStyle;
      }
      if (decorations.HasLineThrough())
      {
        remainingDecorations.Remove(Flag::LineThrough);
        result.Linethrough.DecorationColor = color;
        result.Linethrough.DecorationStyle = decorationStyle;
      }
    };

    auto styleForRenderer = [&](const RenderObject &renderer) -> const css::ComputedStyle &
    {
      return firstLineStyle ? renderer.FirstLineStyle() : renderer.Style();
    };

    const RenderObject *current = &renderer;
    do
    {
      const auto &style = styleForRenderer(*current);
      extractDecorations(style, style.TextDecorationLine());

      if (current->Style().Display() == css::computed::Display::RubyAnnotation)
      {
        return;
      }

      current = current->Parent();

      if (remainingDecorations.IsNone())
      {
        break;
      }

    } while (current && !IsAnchor(current->GetNode()));

    // If we bailed out, use the element we bailed out at (typically a <font> or <a> element).
    if (!remainingDecorations.IsNone() && current)
    {
      extractDecorations(styleForRenderer(*current), remainingDecorations);
    }
  }

  Colour TextDecorationPainter::DecorationColor(const css::ComputedStyle &style,
                                                EnumSet<PaintBehavior> paintBehavior) noexcept
  {
    if (paintBehavior.contains(PaintBehavior::ForceBlackText))
    {
      return Colour::black;
    }

    if (paintBehavior.contains(PaintBehavior::ForceWhiteText))
    {
      return Colour::white;
    }

    return style.ColorResolvingCurrentColor(css::PropertyId::TextDecorationColor);
  }

  TextDecorationPainter::Styles TextDecorationPainter::StylesForRenderer(
    const RenderObject &renderer, css::computed::TextDecorationLine requestedDecorations, bool firstLineStyle,
    EnumSet<PaintBehavior> paintBehavior) noexcept
  {
    if (requestedDecorations.IsNone())
    {
      return {};
    }

    Styles result;
    CollectStylesForRenderer(result, renderer, requestedDecorations, false, paintBehavior);
    if (firstLineStyle)
    {
      CollectStylesForRenderer(result, renderer, requestedDecorations, true, paintBehavior);
    }
    return result;
  }

  css::computed::TextDecorationLine TextDecorationPainter::TextDecorationsInEffectForStyle(
    const TextDecorationPainter::Styles &style) noexcept
  {
    using Flag = css::computed::TextDecorationLine::Flag;

    EnumSet<Flag> decorations;
    if (style.Underline.DecorationColor.IsValid())
    {
      decorations.Add(Flag::Underline);
    }
    if (style.Overline.DecorationColor.IsValid())
    {
      decorations.Add(Flag::Overline);
    }
    if (style.Linethrough.DecorationColor.IsValid())
    {
      decorations.Add(Flag::LineThrough);
    }
    return decorations;
  }
}
