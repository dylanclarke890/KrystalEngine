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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Painting/PaintPhase.hpp"
#include "Krystal.Web/Painting/Text/MarkedText.hpp"
#include "Krystal.Web/Painting/Text/StyledMarkedText.hpp"
#include "Krystal.Web/Painting/Text/TextDecorationPainter.hpp"
#include "Krystal.Web/Painting/Text/TextPaintStyle.hpp"

namespace krys::web
{
  struct PaintInfo;
  class RenderObject;
  class RenderText;
  struct TextBoxSelectableRange;

  /// @brief The parts of @p renderer's text box (@p selectableRange) its document's highlights cover: the
  /// custom highlights styled by `::highlight()` (for @p phase), in priority order, then the text fragments'
  /// highlights.
  KRYS_NODISCARD List<MarkedText>
    CollectMarkedTextsForHighlights(const RenderText &renderer, const TextBoxSelectableRange &selectableRange,
                                    MarkedText::PaintPhase phase) noexcept;

  /// @brief How @p renderer's text is painted on a line styled @p lineStyle.
  KRYS_NODISCARD TextPaintStyle ComputeTextPaintStyle(const RenderText &renderer,
                                                      const css::ComputedStyle &lineStyle,
                                                      const PaintInfo &paintInfo) noexcept;

  /// @brief How @p renderer's text is painted where it isn't marked.
  KRYS_NODISCARD StyledMarkedText::Style ComputeStyleForUnmarkedText(const RenderText &renderer,
                                                                     const css::ComputedStyle &lineStyle,
                                                                     bool isFirstLine,
                                                                     const PaintInfo &paintInfo) noexcept;

  /// @brief @p textsToSubdivide split so they don't partly overlap, each with the style of the frontmost
  /// marked text covering it.
  KRYS_NODISCARD List<StyledMarkedText> SubdivideAndResolve(const List<MarkedText> &textsToSubdivide,
                                                            const RenderText &renderer, bool isFirstLine,
                                                            const PaintInfo &paintInfo);

  /// @brief The colour and style of each of @p requestedDecorations as they apply to @p renderer: from it and
  /// the ancestors they propagate from.
  /// @param firstLineStyle Whether the renderer is on the first line, so ancestors' first line styles
  /// override their styles.
  // FIXME: Decorations from highlight pseudo-elements' styles come with marked text. (There are no spelling
  // and grammar errors; see DIFFERENCES.md.)
  KRYS_NODISCARD TextDecorationPainter::Styles TextDecorationStylesForRenderer(
    const RenderObject &renderer, css::computed::TextDecorationLine requestedDecorations,
    bool firstLineStyle = false, EnumSet<PaintBehavior> paintBehavior = {}) noexcept;
}
