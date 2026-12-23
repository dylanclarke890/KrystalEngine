/*
 * Copyright (c) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationLine.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Layout/Integration/Inline/InlineIteratorSVGTextBox.hpp"
#include "Krystal.Web/Rendering/Selection/TextBoxSelectableRange.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResource.hpp"
#include <utility>

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class GraphicsContext;
  struct PaintInfo;
  class Path;
  class RenderBoxModelObject;
  class RenderSVGInlineText;
  struct SVGTextFragment;

  /// @brief Paints an SVG text box's text fragments: decorations, fill and stroke (with the SVG paint
  /// servers), and selection.
  class SVGTextBoxPainter
  {
  private:
    const inline_iterator::InlineContentBoxPath _textBox;
    const RenderSVGInlineText &_renderer;
    PaintInfo &_paintInfo;
    const TextBoxSelectableRange _selectableRange;
    const LayoutPoint _paintOffset;
    const bool _haveSelection;

    EnumSet<RenderSVGResourceMode> _paintingResourceMode;
    LegacyRenderSVGResource *_legacyPaintingResource {nullptr};

  public:
    SVGTextBoxPainter(const layout_integration::InlineContent &, size_t boxIndex, PaintInfo &,
                      const LayoutPoint &paintOffset) noexcept;

    ~SVGTextBoxPainter() noexcept = default;

    void Paint() noexcept;

    void PaintSelectionBackground() noexcept;

  private:
    KRYS_NODISCARD inline_iterator::SVGTextBoxIterator TextBoxIterator() const noexcept;

    KRYS_NODISCARD const RenderSVGInlineText &Renderer() const noexcept
    {
      return _renderer;
    }

    KRYS_NODISCARD const RenderBoxModelObject &ParentRenderer() const noexcept;

    KRYS_NODISCARD EnumSet<RenderSVGResourceMode> PaintingResourceMode() const noexcept
    {
      return _paintingResourceMode;
    }

    void PaintDecoration(css::computed::TextDecorationLine, const SVGTextFragment &) noexcept;

    void PaintDecorationWithStyle(css::computed::TextDecorationLine, const SVGTextFragment &,
                                  const RenderBoxModelObject &) noexcept;

    void PaintTextWithShadows(const css::ComputedStyle &, TextRun &, const SVGTextFragment &,
                              uint32 startPosition, uint32 endPosition) noexcept;

    void PaintText(const css::ComputedStyle &, const css::ComputedStyle &selectionStyle,
                   const SVGTextFragment &, bool hasSelection, bool paintSelectedTextOnly) noexcept;

    bool AcquireLegacyPaintingResource(GraphicsContext *&, float scalingFactor, RenderBoxModelObject &,
                                       const css::ComputedStyle &) noexcept;

    void ReleaseLegacyPaintingResource(GraphicsContext *&, RenderBoxModelObject &, const Path *) noexcept;

    KRYS_NODISCARD std::pair<uint32, uint32> SelectionStartEnd() const noexcept;
  };

  KRYS_NODISCARD TextRun ConstructTextRun(utf8_stringview, text::TextDirection,
                                          const SVGTextFragment &) noexcept;

  KRYS_NODISCARD RectF SelectionRectForTextFragment(const RenderSVGInlineText &, text::TextDirection,
                                                    const SVGTextFragment &, uint32 startPosition,
                                                    uint32 endPosition) noexcept;

  bool MapStartEndPositionsIntoFragmentCoordinates(uint32 textBoxStart, const SVGTextFragment &,
                                                   uint32 &startPosition, uint32 &endPosition) noexcept;
}
