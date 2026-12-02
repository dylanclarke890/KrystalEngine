/*
 * Copyright (C) 2004, 2005, 2006 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Paint/CompositeOperator.hpp"
#include "Krystal.Paint/GradientSpreadMethod.hpp"
#include "Krystal.Paint/PaintTextStream.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Paint/WindRule.hpp"

namespace krys
{
  class TextStream;
}

namespace krys::web
{
  // Krystal.Paint's, named in Krystal.Web as `web::` too (the CSS value mappings qualify their types so).
  using krys::BlendMode;
  using krys::CompositeMode;
  using krys::CompositeOperator;
  using krys::LineCap;
  using krys::LineJoin;
  using krys::WindRule;

  enum class DocumentMarkerLineStyleMode : uint8
  {
    TextCheckingDictationPhraseWithAlternatives,
    Spelling,
    Grammar,
    AutocorrectionReplacement,
    DictationAlternatives,
  };

  struct DocumentMarkerLineStyle
  {
    DocumentMarkerLineStyleMode Mode;
    Colour Color;
  };

  using krys::GradientSpreadMethod;

  // InterpolationQuality::Default
  // For ImagePaintingOptions, it means:
  //  - Use context image interpolation quality.
  // For GraphicsContext CG it means:
  //  - If the CGImage has shouldInterpolate == true, use High
  //  - Else use None
  // For GraphicsContext Cairo it means:
  //  - Use Medium
  //
  // FIXME: Remove InterpolationQuality::Default since it does not mean what it should
  // obviously mean and because the CG context behavior is unusable in general case where
  // the draw call sites cannot track where the native images are generated from.
  enum class InterpolationQuality : uint8
  {
    Default,
    DoNotInterpolate,
    Low,
    Medium,
    High,
  };

  enum HorizontalAlignment
  {
    AlignLeft,
    AlignRight,
    AlignHCenter,
  };

  /// @brief How a border, outline or text decoration line is drawn.
  enum class LineStyle : uint8
  {
    NoStroke,
    SolidStroke,
    DottedStroke,
    DashedStroke,
    DoubleStroke,
    WavyStroke,
  };

  enum class TextDrawingMode : uint8
  {
    Fill,
    Stroke,
  };

  consteval TextDrawingMode MaxEnumValue(TextDrawingMode) noexcept
  {
    return TextDrawingMode::Stroke;
  }

  using TextDrawingModeFlags = EnumSet<TextDrawingMode>;

  enum TextBaseline
  {
    AlphabeticTextBaseline,
    TopTextBaseline,
    MiddleTextBaseline,
    BottomTextBaseline,
    IdeographicTextBaseline,
    HangingTextBaseline,
  };

  enum TextAlign
  {
    StartTextAlign,
    EndTextAlign,
    LeftTextAlign,
    CenterTextAlign,
    RightTextAlign,
  };

  /// @brief The name of @p op, or of @p blendOp when it isn't `normal`.
  KRYS_NODISCARD std::string_view CompositeOperatorName(CompositeOperator op, BlendMode blendOp) noexcept;

  /// @brief Sets @p blendMode to the blend mode named @p name.
  /// @return False, leaving @p blendMode as it is, if @p name isn't a blend mode.
  bool ParseBlendMode(utf8_stringview name, BlendMode &blendMode) noexcept;

  /// @brief Sets @p op and @p blendOp to the compositing operator or blend mode named @p name (a blend mode
  /// composites with `source-over`), as `globalCompositeOperation` names them.
  /// @return False, leaving both as they are, if @p name is neither.
  bool ParseCompositeAndBlendOperator(utf8_stringview name, CompositeOperator &op,
                                      BlendMode &blendOp) noexcept;

  TextStream &operator<<(TextStream &ts, InterpolationQuality interpolationQuality) noexcept;

  TextStream &operator<<(TextStream &ts, LineStyle lineStyle) noexcept;

  TextStream &operator<<(TextStream &ts, TextDrawingMode textDrawingMode) noexcept;
}
