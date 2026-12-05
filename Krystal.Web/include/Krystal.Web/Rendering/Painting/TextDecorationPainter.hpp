/*
 * (C) 1999 Lars Knoll (knoll@kde.org)
 * (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2004-2017 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/Rendering/Painting/PaintPhase.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Style/InlineTextBoxStyle.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web
{
  class FontCascade;
  class GraphicsContext;
  class RenderObject;
  class RenderStyle;
  struct TextRun;

  /// @brief Paints text decorations (underlines, overlines and line-throughs) and their shadows: underlines
  /// and overlines under the text (skipping its ink), line-throughs over it.
  class TextDecorationPainter
  {
  private:
    GraphicsContext &_context;
    bool _isPrinting {false};
    WritingMode _writingMode;
    const css::computed::TextShadows &_shadow;
    const FontCascade &_font;

  public:
    struct Styles
    {
      struct DecorationStyleAndColor
      {
        Colour DecorationColor;
        css::computed::TextDecorationStyle DecorationStyle {css::computed::TextDecorationStyle::Solid};
      };

      DecorationStyleAndColor Underline;
      DecorationStyleAndColor Overline;
      DecorationStyleAndColor Linethrough;

      KRYS_NODISCARD bool operator==(const Styles &other) const noexcept;
    };

    struct BackgroundDecorationGeometry
    {
      PointF TextOrigin;
      PointF BoxOrigin;
      float TextBoxWidth {0.f};
      float TextDecorationThickness {0.f};
      float UnderlineOffset {0.f};
      float OverlineOffset {0.f};
      float LinethroughCenter {0.f};
      float ClippingOffset {0.f};
      WavyStrokeParameters WavyParameters;
    };

    struct ForegroundDecorationGeometry
    {
      PointF BoxOrigin;
      float TextBoxWidth {0.f};
      float TextDecorationThickness {0.f};
      float LinethroughCenter {0.f};
      WavyStrokeParameters WavyParameters;
    };

    TextDecorationPainter(GraphicsContext &context, const FontCascade &font,
                          const css::computed::TextShadows &shadow, bool isPrinting,
                          WritingMode writingMode) noexcept;

    /// @brief Paints the underlines and overlines of @p textRun (and the shadows of all its decorations).
    void PaintBackgroundDecorations(const RenderStyle &style, const TextRun &textRun,
                                    const BackgroundDecorationGeometry &decorationGeometry,
                                    css::computed::TextDecorationLine decorationType,
                                    const Styles &decorationStyle) noexcept;

    /// @brief Paints the line-through, over the text.
    void PaintForegroundDecorations(const ForegroundDecorationGeometry &foregroundDecorationGeometry,
                                    const Styles &decorationStyle) noexcept;

    /// @brief The colour decorations are painted in with @p style.
    KRYS_NODISCARD static Colour DecorationColor(const RenderStyle &style,
                                                 EnumSet<PaintBehavior> paintBehavior = {}) noexcept;

    /// @brief The colour and style of each of @p requestedDecorations as they apply to @p renderer: from it
    /// and the ancestors they propagate from.
    /// @param firstLineStyle Whether the renderer is on the first line, so ancestors' first line styles
    /// override their styles.
    /// FIXME: Decorations from highlight pseudo-elements' styles come with marked text. (There are no
    /// spelling and grammar errors; see DIFFERENCES.md.)
    KRYS_NODISCARD static Styles StylesForRenderer(const RenderObject &renderer,
                                                   css::computed::TextDecorationLine requestedDecorations,
                                                   bool firstLineStyle = false,
                                                   EnumSet<PaintBehavior> paintBehavior = {}) noexcept;

    /// @brief The decorations @p style has a colour for.
    KRYS_NODISCARD static css::computed::TextDecorationLine
      TextDecorationsInEffectForStyle(const TextDecorationPainter::Styles &style) noexcept;

  private:
    void PaintLineThrough(const ForegroundDecorationGeometry &foregroundDecorationGeometry,
                          const Colour &color, const Styles &decorationStyle) noexcept;
  };
}
