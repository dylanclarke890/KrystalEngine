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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web::css
{
  class ComputedStyle;
  enum class KeywordId : uint16;
}

namespace krys::web
{
  class Document;
  struct SettingsValues;
}

namespace krys::web::css
{
  /// @brief The largest font size used, which keeps platforms from failing on larger ones.
  constexpr float MaximumAllowedFontSize = 1000000.0f;

  /// @brief Which of the user's minimum font sizes apply to a size.
  enum class MinimumFontSizeRule : uint8
  {
    /// Neither, nor the zoom.
    None,
    /// `SettingsValues::MinimumFontSize`.
    Absolute,
    /// That, and `SettingsValues::MinimumLogicalFontSize` unless the page asks for a smaller absolute size.
    AbsoluteAndRelative,
  };

  struct ComputedFontSize
  {
    float Size {0.0f};
    float UsedZoomFactor {1.0f};
  };

  /// @brief @p specifiedSize with the zoom and the minimum and maximum sizes applied.
  /// @param isAbsoluteSize Whether it was given in absolute units, rather than relative to the user's size.
  KRYS_NODISCARD float ComputedFontSizeFromSpecifiedSize(float specifiedSize, bool isAbsoluteSize,
                                                         float zoomFactor, MinimumFontSizeRule rule,
                                                         const SettingsValues &settings) noexcept;

  /// @brief As above, with the zoom of @p style and the text zoom of the document's frame.
  /// @param useSVGZoomRules Whether the zoom applies to the drawing as a whole instead.
  KRYS_NODISCARD ComputedFontSize ComputedFontSizeFromSpecifiedSize(float specifiedSize, bool isAbsoluteSize,
                                                                    bool useSVGZoomRules,
                                                                    const ComputedStyle &style,
                                                                    const Document &document) noexcept;

  KRYS_NODISCARD float ComputedFontSizeFromSpecifiedSizeForSVGInlineText(float specifiedSize,
                                                                         bool isAbsoluteSize,
                                                                         float zoomFactor,
                                                                         const Document &document) noexcept;

  /// @brief The size of @p keyword, from `xx-small` to `xxx-large`. `medium` is the user's default size.
  /// @param isMonospace Whether that's the default for monospace fonts, which is smaller.
  KRYS_NODISCARD float FontSizeForKeyword(KeywordId keyword, bool isMonospace, const SettingsValues &settings,
                                          bool isQuirksMode = false) noexcept;

  KRYS_NODISCARD float FontSizeForKeyword(KeywordId keyword, bool isMonospace,
                                          const Document &document) noexcept;

  /// @brief The size from 1 to 7, as in `<font size>`, nearest to @p pixelSize.
  KRYS_NODISCARD int32 LegacyFontSizeForPixelSize(int32 pixelSize, bool isMonospace,
                                                  const Document &document) noexcept;
}
